// The trial of QRhi (--qrhi): Metal on macOS, Direct3D 11 on Windows, OpenGL on Linux.
//
// Compares its pictures with those of the usual drawing (ShaderDrawing), of the same scene
// in another window: a window can only use one graphics API. What RhiDrawing doesn't draw
// yet, such as the small axes in the corner, is left out of both.
//
// "times" measures the drawing that TOPMOD_DRAWING says, in a window of its own.

#include <QtTest>
#include <QtWidgets>

#include <rhi/qrhi.h>

#include "drawing_choice.hh"
#include "drawing_compare.hh"
#include "MainWindow.hh"
#include "RhiSurface.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

class Window : public MainWindow {
public:
  DLFLObject& mesh() { return object; }
};

// The usual drawing without the small axes
class WithoutAxes : public ViewDrawing {
  ViewDrawing& d;
public:
  explicit WithoutAxes(ViewDrawing& drawing) : d(drawing) {}
  void initialize(const ViewScene& s) override { d.initialize(s); }
  void draw(const ViewScene& s) override { d.draw(s); }
  void drawAxisIndicator(const ViewScene&) override {}
  bool isCurrent(const ViewScene& s) override { return d.isCurrent(s); }
  void release() override { d.release(); }
  std::vector<PickHit<DLFLVertexPtr>> pickVertices(const ViewScene& s, const PickArea& a) override { return d.pickVertices(s, a); }
  std::vector<PickHit<DLFLEdgePtr>> pickEdges(const ViewScene& s, const PickArea& a) override { return d.pickEdges(s, a); }
  std::vector<PickHit<DLFLFacePtr>> pickFaces(const ViewScene& s, const PickArea& a, bool f) override { return d.pickFaces(s, a, f); }
  std::vector<PickHit<DLFLFaceVertexPtr>> pickCorners(const ViewScene& s, const PickArea& a, DLFLFacePtr f) override { return d.pickCorners(s, a, f); }
  std::vector<PickHit<int>> pickAxes(const ViewScene& s, const PickArea& a) override { return d.pickAxes(s, a); }
};

class RhiTests : public QObject {
  Q_OBJECT

  Window *window = NULL;
  GLWidget *view = NULL;       // the usual drawing
  QWidget *rhiWindow = NULL;
  GLWidget *rhiView = NULL;
  std::unique_ptr<WithoutAxes> usual;
  QTemporaryDir dir;
  int samplesOfProgram = 0;
  QString loaded, pictures;
  qint64 toFirstPicture = 0;   // from before the window was made, in ms

  RhiSurface& surface() { return *static_cast<RhiSurface*>(rhiView->mSurface.get()); }

  // One that this system never has
  static QRhiWidget::Api otherApi() {
#ifdef Q_OS_MACOS
    return QRhiWidget::Api::Direct3D11;
#else
    return QRhiWidget::Api::Metal;
#endif
  }

  // ---- The scene, as in drawing_tests.cc

  void open(const QString& name, const QByteArray& text) {
    QFile file(dir.filePath(name));
    QVERIFY(file.open(QIODevice::WriteOnly) && file.write(text) == text.size());
    file.close();
    window->setModified(false);
    window->loadFile(file.fileName());
  }
  void load(const QString& model) {
    view->clearSelected();
    if ( loaded == model ) return;
    loaded = model;
    window->setModified(false);
    if ( model == "cube" ) window->loadCube();
    else if ( model == "concave" ) open("concave.obj", concaveModel());
    else if ( model == "joined" ) { open("joined.obj", boxes(plateBoxes)); joinBoxes(); view->recomputePatches(); }
    else if ( model == "holes" ) window->loadFile(TOPMOD_MODELS "/genus3hexa1.obj");
    else if ( model == "generated" ) window->loadFile(TOPMOD_TEST_DATA "/generated.obj");
    else if ( model == "colored" ) {
      open("colored.obj", torus(16, 10));
      const RGBColor colors[] = { RGBColor(0.9, 0.1, 0.1), RGBColor(0.1, 0.7, 0.2), RGBColor(0.15, 0.25, 0.9), RGBColor(0.95, 0.9, 0.2) };
      int i = 0;
      DLFLFacePtrArray faces;
      window->mesh().getFaces(faces);
      for ( DLFLFacePtr f : faces ) if ( const int c = i++ % 5 ) f->setMaterial(window->mesh().addMaterial(colors[c - 1]));
      view->recomputePatches();
    }
    view->recomputeNormals();
    window->clearUndoList();
  }
  void joinBoxes() {
    DLFLObject& o = window->mesh();
    for ( int i = 1; i < 4; i++ ) {
      DLFLFaceVertexPtr from = NULL, to = NULL;
      for ( auto f = o.beginFace(); f != o.endFace(); ++f ) {
        DLFLFaceVertexPtrArray corners;
        (*f)->getCorners(corners);
        bool level = true;
        for ( DLFLFaceVertexPtr c : corners ) level = level && c->vertex->coords[2] == 1;
        if ( !level ) continue;
        for ( DLFLFaceVertexPtr c : corners ) {
          const Vector3d p = c->vertex->coords;
          const auto at = [&](int box) { return p[0] == (i < 3 ? plateBoxes[box].low : plateBoxes[box].high)[0] && p[1] == plateBoxes[box].low[1]; };
          if ( at(0) ) from = c;
          if ( at(i) ) to = c;
        }
      }
      QVERIFY(from && to && from->getFacePtr() != to->getFacePtr());
      QVERIFY(DLFL::insertEdge(&o, from, to) != NULL);
    }
  }
  void lookFrom(const Vector3d& eye, const Vector3d& up = Vector3d(0, 1, 0)) {
    *view->mCamera = PerspCamera(eye, Vector3d(0, 0, 0), up);
    std::vector<Vector3d> points;
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) points.push_back((*v)->coords);
    view->frame(points);
  }
  void useRenderer(int i) { QVERIFY(QMetaObject::invokeMethod(window, rendererSlots[i][1], Qt::DirectConnection)); }
  void plain(const QString& model) {
    GeometryRenderer *gr = GeometryRenderer::instance();
    gr->drawWireframe = true;
    gr->drawSilhouette = gr->drawVertices = gr->drawFaceCentroids = gr->drawFaceNormals = false;
    if ( DLFLRenderer::isReversed() ) view->toggleObjectOrientation();
    if ( gr->antialiasing ) view->toggleAntialiasing();
    view->mShowSelectionWindow = view->mShowHUD = false;
    view->setRenderingEnabled(true);
    view->setViewportColor(Qt::white);
    view->setWireframeThickness(1);
    window->mesh().tr.reset();
    load(model);
    lookFrom(Vector3d(10, 10, 10));
    useRenderer(2);
  }

  struct Extra { const char *name; std::function<void()> show; };
  const QList<Extra> extras = {
    { "without edges", []() { GeometryRenderer::instance()->drawWireframe = false; } },
    { "silhouette", []() { GeometryRenderer::instance()->drawSilhouette = true; GeometryRenderer::instance()->drawWireframe = false; } },
    { "wide lines", [this]() { view->setWireframeThickness(3); } },
    // Edges and faces that the near plane cuts
    { "from nearby", [this]() {
        const Vector3d middle = view->mCamera->getCenter(), eye = view->mCamera->getEye();
        *view->mCamera = PerspCamera(middle + 0.45*(eye - middle), middle, Vector3d(0, 1, 0)); } },
    { "from inside", [this]() {
        const Vector3d middle = view->mCamera->getCenter(), eye = view->mCamera->getEye();
        *view->mCamera = PerspCamera(middle + 0.12*(eye - middle), middle, Vector3d(0, 1, 0)); } },
    { "from below, tilted", [this]() { lookFrom(Vector3d(-7, -5, 6), Vector3d(0.4, 1, 0)); } },
    { "from far away", [this]() { *view->mCamera = PerspCamera(Vector3d(40, 25, 30), Vector3d(0, 0, 0), Vector3d(0, 1, 0)); } },
    { "with a wide angle", [this]() { view->mCamera->setFOV(110); } },
  };
  const QList<Extra> once = {
    { "from the front", [this]() { lookFrom(Vector3d(0, 0, 10)); } },
    { "from the back", [this]() { lookFrom(Vector3d(0, 0, -10)); } },
    { "from the right", [this]() { lookFrom(Vector3d(10, 0, 0)); } },
    { "from the left", [this]() { lookFrom(Vector3d(-10, 0, 0)); } },
    { "from the top", [this]() { lookFrom(Vector3d(0, 10, 0), Vector3d(0, 0, -1)); } },
    { "smooth lines", [this]() { view->toggleAntialiasing(); } },
    { "inside out", [this]() { view->toggleObjectOrientation(); } },
    { "another background", [this]() { view->setViewportColor(QColor(90, 100, 140)); } },
    { "moved and stretched", [this]() {
        auto& m = window->mesh().tr.transform;
        m[0][3] = 0.3; m[1][3] = -0.4; m[0][0] = 1.3; m[2][2] = 0.6; } },
    { "without the model", [this]() { view->setRenderingEnabled(false); } },
  };

  // ---- Both pictures

  void showSame() {
    *rhiView->mCamera = *view->mCamera;
    rhiView->mViewportColor = view->mViewportColor;
    rhiView->renderObject = view->renderObject;
    rhiView->mAntialiasing = view->mAntialiasing;
    rhiView->renderer = view->renderer;
    rhiView->mShowHUD = view->mShowHUD;
    rhiView->mShowSelectionWindow = view->mShowSelectionWindow;
    rhiView->mSelectionWindowStartX = view->mSelectionWindowStartX;
    rhiView->mSelectionWindowStartY = view->mSelectionWindowStartY;
    if ( rhiView->size() != view->size() ) rhiView->setFixedSize(view->size());
  }
  QImage usualPicture() {
    view->setDrawing(usual.get());
    QImage image = view->grabFramebuffer();
    // The colors as OpenGL drew them. Smooth lines leave its picture a bit transparent,
    // and converting it would divide the colors by that; QRhi's picture stays opaque.
    if ( image.format() == QImage::Format_ARGB32_Premultiplied ) image.reinterpretAsFormat(QImage::Format_RGB32);
    return image.convertToFormat(QImage::Format_RGB32);
  }
  // The usual drawing of the scene as in a mirror, upside down, and turned back: the same
  // picture, but for the places in each pixel where OpenGL takes its samples, which are
  // mirrored then. Direct3D and Metal count y downwards, so theirs are at those places.
  QImage usualPictureMirrored() {
    const Transformation tr = window->mesh().tr;
    // The plane through the eye and across the view that is level in the picture
    double all[4][4], proj[4][4];
    view->mCamera->getMatrices(view->width(), view->height(), all, proj);
    const Vector3d up(all[1][0], all[1][1], all[1][2]);
    const double shift = all[1][3]; // y on the screen is up*p + shift
    double before[16];
    window->mesh().tr.fillArrayColumnMajor(before);
    auto& m = window->mesh().tr.transform;
    for ( int c = 0; c < 4; c++ ) {
      double along = c == 3 ? shift : 0;
      for ( int k = 0; k < 3; k++ ) along += up[k]*before[4*c + k];
      for ( int k = 0; k < 3; k++ ) m[k][c] = before[4*c + k] - 2*along*up[k];
    }
    // The other side of the faces looks this way in the mirror. The silhouette is then as
    // wide as the edges, so they get its width for this picture.
    const bool silhouette = GeometryRenderer::instance()->drawSilhouette;
    const double width = DLFLRenderer::wireframeThickness();
    if ( silhouette ) view->getRenderer()->setWireframeThickness(DLFLRenderer::silhouetteThickness());
    view->toggleObjectOrientation();
    const QImage image = usualPicture();
    view->toggleObjectOrientation();
    view->getRenderer()->setWireframeThickness(width);
    window->mesh().tr = tr;
    return image.transformed(QTransform::fromScale(1, -1));
  }
  QImage rhiPicture() {
    showSame();
    return rhiView->grabFramebuffer().convertToFormat(QImage::Format_RGB32);
  }
  static int otherColors(const QImage& image) {
    int n = 0;
    const QRgb back = image.pixel(image.width() - 5, 5);
    for ( int y = 0; y < image.height(); y++ )
      for ( int x = 0; x < image.width(); x++ ) n += image.pixel(x, y) != back;
    return n;
  }
  void keep(const QImage& a, const QImage& b) {
    if ( pictures.isEmpty() ) return;
    QString name = QString("qrhi-%1-%2-%3.png").arg(QTest::currentTestFunction(), QTest::currentDataTag() ? QTest::currentDataTag() : "").arg(view->devicePixelRatioF()*100);
    name.replace(QRegularExpression("[ ,:/]+"), "-");
    const QString file = QDir(pictures).filePath(name);
    if ( besides(a, b).save(file) ) qInfo("The usual picture, the one of QRhi, and where they differ: %s", qPrintable(file));
  }
  void compare(const QImage& a, const QImage& b) {
    const Difference d = comparePictures(a, b);
    if ( d.tooMuch() || qEnvironmentVariableIntValue("TOPMOD_ALL_PICTURES") ) keep(a, b);
    if ( d.pixels || d.boxes ) qInfo("%s", qPrintable(d.text()));
    QVERIFY2(!d.tooMuch(), qPrintable(d.text()));
  }

private slots:
  void initTestCase() {
    QTest::failOnWarning(QRegularExpression("QObject::connect"));
    QVERIFY(dir.isValid());
    pictures = qEnvironmentVariable("TOPMOD_PICTURES");
    if ( !pictures.isEmpty() ) QVERIFY(QDir().mkpath(pictures));
    QElapsedTimer sinceStart;
    sinceStart.start();
    window = new Window;
    view = window->getActive();
    window->resize(760, 640);
    window->move(20, 40);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QTRY_VERIFY(view->isValid());
    (void)view->grabFramebuffer();
    toFirstPicture = sinceStart.elapsed();
    window->mToolOptionsDockWidget->hide();
    // At 150% too, a whole number of pixels: OpenGL's view leaves out the part of a pixel
    // at the top, and QRhiWidget draws a whole one there
    QCoreApplication::processEvents();
    view->setFixedSize(view->width() & ~1, view->height() & ~1);
    QTRY_COMPARE(view->height() % 2, 0);
    QCoreApplication::processEvents();
    if ( view->context() ) {
      view->makeCurrent();
      qInfo("usual view: scale factor %g, %d by %d, OpenGL %s on %s", view->devicePixelRatioF(), view->width(), view->height(),
        reinterpret_cast<const char*>(glGetString(GL_VERSION)), reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    }
    if ( !drawingChoice().isEmpty() ) return; // only "times"

    QVERIFY2(view->context()->format().profile() == QSurfaceFormat::CoreProfile, "the usual drawing needs a core profile");
    usual.reset(new WithoutAxes(view->mShaderDrawing));
    GLfloat widths[2] = { 0, 0 }, step = 0;
    GLint samples = 0;
    view->grabFramebuffer(); // and its framebuffer is there
    view->makeCurrent();
    glGetIntegerv(GL_SAMPLES, &samples);
    glGetFloatv(GL_SMOOTH_LINE_WIDTH_RANGE, widths);
    glGetFloatv(GL_SMOOTH_LINE_WIDTH_GRANULARITY, &step);

    QString why;
    QVERIFY2(GLWidget::useRhi(&why), qPrintable(why));
    rhiWindow = new QWidget;
    rhiWindow->setAttribute(Qt::WA_ShowWithoutActivating);
    rhiView = new GLWidget(500, 600, view->getRenderer(), QColor(255, 255, 255, 255), QColor(255, 255, 255, 255), &window->mesh(), rhiWindow);
    GLWidget::sUsesRhi = false;
    rhiView->setFixedSize(view->size());
    // The Mesa of GitHub's Windows has one sample in each pixel, and Direct3D has four
    // there. Jagged lines can't be compared with smooth ones, so both get the same.
    samplesOfProgram = surface().sampleCount();
    surface().setSampleCount(samples > 1 ? samples : 1);
    qInfo("samples for each pixel: %d in the program with --qrhi, and %d in this comparison, as the usual view has", samplesOfProgram, surface().sampleCount());
    rhiWindow->move(qMin(window->frameGeometry().right() + 10, window->screen()->availableGeometry().right() - 100), window->frameGeometry().top());
    rhiWindow->show();
    rhiWindow->raise();
    QVERIFY(QTest::qWaitForWindowExposed(rhiWindow));
    QTRY_VERIFY(rhiView->isValid());
    QCOMPARE(rhiView->devicePixelRatioF(), view->devicePixelRatioF());

    // The usual drawing takes the least width of a line and its steps from this OpenGL.
    // The comparison is about how lines are drawn, so both get the same here.
    const double least = widths[0] > 0 && widths[1] > 1 ? widths[0] : 0.5, steps = step > 0 && step <= 0.5f ? step : 0.125;
    qInfo("lines: from %g wide, in steps of %g; the program with --qrhi has 0.5 and 0.125", least, steps);
    surface().drawing().setLineWidths(least, steps);
  }
  void cleanupTestCase() {
    delete rhiWindow;
    if ( view ) view->setDrawing(NULL);
    window->setModified(false);
    delete window;
  }

  // Compiled for each graphics API, so that the installed program needs no compiler
  void shaders() {
    for ( const char *name : { "faces.vert", "faces.frag", "lines.vert", "lines.frag", "overlay.vert", "overlay.frag" } ) {
      QFile file(QString(":/shaders/%1.qsb").arg(name));
      QVERIFY2(file.open(QIODevice::ReadOnly), name);
      const QShader shader = QShader::fromSerialized(file.readAll());
      QVERIFY2(shader.isValid(), name);
      QSet<int> sources;
      for ( const QShaderKey& key : shader.availableShaders() ) sources << key.source();
#ifdef Q_OS_WIN
      QVERIFY2(sources.contains(QShader::DxbcShader) && !sources.contains(QShader::HlslShader), "Direct3D would need a shader compiler");
#endif
      QVERIFY2(shader.availableShaders().contains(QShaderKey(QShader::GlslShader, QShaderVersion(330))), name);
      QVERIFY2(sources.contains(QShader::MslShader), name);
    }
  }

  void saysWhatIsUsed() {
    QVERIFY(surface().rhi());
    const QRhiDriverInfo info = surface().rhi()->driverInfo();
    qInfo("QRHI %s on %s (%s), %d samples for each pixel, scale factor %g, view of %d by %d pixels", surface().rhi()->backendName(), info.deviceName.constData(),
      info.deviceType == QRhiDriverInfo::CpuDevice ? "software" : info.deviceType == QRhiDriverInfo::VirtualDevice ? "virtual" : "or not known to be software",
      surface().renderTarget()->sampleCount(), rhiView->devicePixelRatioF(), surface().renderTarget()->pixelSize().width(), surface().renderTarget()->pixelSize().height());
#if defined(Q_OS_WIN)
    QCOMPARE(int(surface().rhi()->backend()), int(QRhi::D3D11));
#elif defined(Q_OS_MACOS)
    QCOMPARE(int(surface().rhi()->backend()), int(QRhi::Metal));
#else
    QCOMPARE(int(surface().rhi()->backend()), int(QRhi::OpenGLES2));
#endif
    QCOMPARE(samplesOfProgram, surface().rhi()->supportedSampleCounts().contains(4) ? 4 : 1);
    QCOMPARE(surface().renderTarget()->sampleCount(), surface().sampleCount());
  }

  // Without a graphics API: said before there is a window, or else in the view
  void noGraphics() {
    QString why;
    QVERIFY(!RhiSurface::isPossible(otherApi(), &why));
    QVERIFY2(!why.isEmpty(), "it must say why");
    qInfo("it says: %s", qPrintable(why));
    QWidget other;
    other.setAttribute(Qt::WA_ShowWithoutActivating);
    RhiSurface broken(*rhiView, otherApi());
    broken.setParent(&other);
    broken.setGeometry(0, 0, 300, 200);
    other.resize(300, 200);
    broken.show();
    other.show();
    QTRY_VERIFY(broken.findChild<QLabel*>("rhiFailure"));
    QLabel *said = broken.findChild<QLabel*>("rhiFailure");
    QVERIFY(said->isVisible());
    QVERIFY(said->text().contains("--qrhi"));
    QCOMPARE(said->geometry(), broken.rect());
  }

  void draws_data() {
    QTest::addColumn<QString>("model");
    QTest::addColumn<int>("renderer");
    QTest::addColumn<QString>("extra");
    const auto row = [](const QString& model, int renderer, const QString& extra) {
      QTest::newRow(qPrintable(model + ", " + rendererSlots[renderer][0] + (extra.isEmpty() ? "" : ", " + extra))) << model << renderer << extra;
    };
    // The renderers without textures and patches
    for ( const QString& model : models ) {
      for ( int r : { 0, 1, 2, 6 } ) row(model, r, QString());
      for ( const Extra& e : std::as_const(extras) ) row(model, 2, e.name);
    }
    for ( const Extra& e : std::as_const(once) ) row("colored", 2, e.name);
  }
  void draws() {
    QFETCH(QString, model);
    QFETCH(int, renderer);
    QFETCH(QString, extra);
    plain(model);
    useRenderer(renderer);
    for ( const Extra& e : extras + once ) if ( extra == e.name ) e.show();
    const QImage a = usualPicture(), b = rhiPicture();
    const int drawn = otherColors(a), few = extra == "from far away" ? 100 : a.width()*a.height()/1000;
    if ( extra == "without the model" ) QCOMPARE(drawn, 0);
    else QVERIFY2(drawn > few, qPrintable(QString("%1 pixels are drawn").arg(drawn)));
    // Which of the two has its samples where this graphics API has them
    const bool sameSamples = surface().rhi()->backend() == QRhi::OpenGLES2;
    const QImage mirrored = usualPictureMirrored();
    const Difference plainly = comparePictures(a, b), inMirror = comparePictures(mirrored, b), itself = comparePictures(a, mirrored);
    qInfo("SAMPLES boxes that differ: %d as it is, %d mirrored; the usual drawing from itself mirrored: %d", plainly.boxes, inMirror.boxes, itself.boxes);
    compare(sameSamples ? a : mirrored, b);
  }

  // The selection box and the numbers, which QPainter draws: in the picture that Save
  // Viewport Screenshot takes, over the model
  void overlays() {
    plain("colored");
    const QImage without = rhiPicture();
    // The box goes from here to the mouse, wherever that is
    view->mShowSelectionWindow = view->mShowHUD = true;
    view->mSelectionWindowStartX = view->width()/2;
    view->mSelectionWindowStartY = view->height()/2;
    const QImage with = rhiPicture();
    QCOMPARE(with.size(), without.size());
    // The band with the numbers at the bottom darkens what is behind it, but doesn't hide it
    const int y = with.height() - 4;
    int darker = 0;
    for ( int x = 0; x < with.width(); x++ ) darker += qGray(with.pixel(x, y)) < qGray(without.pixel(x, y)) - 40;
    QVERIFY2(darker > with.width()*9/10, qPrintable(QString::number(darker)));
    // What isn't under it is the same, the model included
    const int below = with.height()/10;
    QCOMPARE(with.copy(0, 0, with.width()/4, below), without.copy(0, 0, with.width()/4, below));
    QVERIFY(otherColors(with) > with.width()*with.height()/20);
    // As QPainter puts it on the picture itself
    QImage painted = without, onTop(without.size(), QImage::Format_ARGB32_Premultiplied);
    painted.setDevicePixelRatio(1);
    // On an opaque picture, Windows gives the letters colored borders
    onTop.fill(Qt::transparent);
    QPainter painter(&onTop);
    painter.scale(double(painted.width())/rhiView->width(), double(painted.height())/rhiView->height());
    rhiView->drawOverlays(&painter);
    painter.end();
    QPainter(&painted).drawImage(0, 0, onTop);
    compare(painted, with);
    view->mShowSelectionWindow = view->mShowHUD = false;
  }

  // While the view turns and the box is there, the box is in each picture
  void overlayInEveryPicture() {
    plain("colored");
    showSame();
    rhiView->mShowHUD = true;
    const int before = surface().mFrames;
    for ( int i = 0; i < 20; i++ ) {
      rhiView->zoomIn();
      const QImage image = rhiView->grabFramebuffer().convertToFormat(QImage::Format_RGB32);
      QVERIFY2(qGray(image.pixel(3, image.height() - 4)) < 160, qPrintable(QString("not in picture %1").arg(i)));
    }
    QVERIFY(surface().mFrames >= before + 20);
    rhiView->mShowHUD = false;
  }

  // The mouse on the view that isn't OpenGL's: the same faces, edges and vertices
  void picks() {
    plain("colored");
    showSame();
    int found = 0;
    for ( int y = 20; y < view->height(); y += 25 )
      for ( int x = 20; x < view->width(); x += 25 ) {
        QCOMPARE(rhiView->selectFace(x, y), view->selectFace(x, y));
        QCOMPARE(rhiView->selectEdge(x, y), view->selectEdge(x, y));
        QCOMPARE(rhiView->selectVertex(x, y), view->selectVertex(x, y));
        found += view->selectFace(x, y) != NULL;
      }
    QVERIFY(found > 20);
    // And real events reach the view, through what it draws on
    QCOMPARE(rhiWindow->childAt(rhiView->geometry().center()), static_cast<QWidget*>(rhiView));
  }

  // A turning model of 200,000 faces with edges, until the graphics device is done
  void times() {
    if ( drawingChoice().isEmpty() ) QSKIP("only with TOPMOD_DRAWING");
    plain("cube");
    open("large.obj", torus(500, 400));
    loaded = "large";
    QCOMPARE(int(window->mesh().num_faces()), 200000);
    const bool rhi = drawingChoice() == "qrhi";
    RhiSurface *drawnOn = rhi ? static_cast<RhiSurface*>(view->mSurface.get()) : NULL;
    lookFrom(Vector3d(10, 10, 10));
    const PerspCamera turned = *view->mCamera;
    lookFrom(Vector3d(10, 9, 11));
    const PerspCamera straight = *view->mCamera;
    view->recomputeNormals();
    useRenderer(2);
    ShaderDrawing shaders;
    CalculatedPicking fixed;
    Timed timed(drawingChoice() == "old" ? static_cast<ViewDrawing&>(fixed) : shaders);
    std::vector<double>& ms = rhi ? drawnOn->mMilliseconds : timed.milliseconds;
    // The first one: nothing of the model or of the shaders is there yet
    if ( rhi ) {
      drawnOn->mMeasures = true;
      drawnOn->mDrawing.release();
      drawnOn->mDrawing.start(drawnOn->rhi(), drawnOn->renderTarget());
      ms.clear();
      (void)view->grabFramebuffer();
    }
    else view->setDrawing(&timed);
    for ( int i = 0; i < 100 && ms.empty(); i++ ) { QTest::qWait(10); view->repaint(); }
    QVERIFY2(!ms.empty(), "the window isn't painted");
    const double first = ms.front();
    ms.clear();
    QElapsedTimer total;
    total.start();
    bool in = false;
    while ( total.elapsed() < 30000 && (ms.size() < 5 || (ms.size() < 60 && total.elapsed() < 3000)) ) {
      const size_t before = ms.size();
      in = !in;
      *view->mCamera = in ? turned : straight;
      view->cameraMoved();
      while ( ms.size() == before && total.elapsed() < 30000 ) QApplication::processEvents(QEventLoop::AllEvents, 5);
    }
    std::sort(ms.begin(), ms.end());
    QVERIFY(ms.size() >= 5);
    const std::vector<double> shown = ms;
    // The same without the window: there, a graphics API can wait until the screen has
    // shown the last picture, which has nothing to do with the model
    ms.clear();
    total.restart();
    while ( total.elapsed() < 30000 && (ms.size() < 5 || (ms.size() < 60 && total.elapsed() < 3000)) ) {
      in = !in;
      *view->mCamera = in ? turned : straight;
      view->mOnlyCameraMoved = true;
      (void)view->grabFramebuffer();
    }
    std::sort(ms.begin(), ms.end());
    QVERIFY(ms.size() >= 5);
    const QByteArray device = rhi ? QByteArray(drawnOn->rhi()->backendName()) + " on " + drawnOn->rhi()->driverInfo().deviceName
      : QByteArray("OpenGL on ") + (view->makeCurrent(), reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    qInfo("TIME 200000 faces with edges, %s, %s: %.1f ms while it turns (median of %d pictures, %.1f to %.1f), %.1f ms in the window, %.1f ms for its first picture; %lld ms from the start to the picture of the cube",
      drawingChoice().constData(), device.constData(), ms[ms.size()/2], int(ms.size()), ms.front(), ms.back(), shown[shown.size()/2], first, (long long)toFirstPicture);
    QVERIFY(otherColors(view->grabFramebuffer().convertToFormat(QImage::Format_RGB32)) > view->width()*view->height()/10);
    if ( !rhi ) { view->setDrawing(NULL); view->makeCurrent(); shaders.release(); }
  }
};

int main(int argc, char **argv) {
#ifdef _MSC_VER
  _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
  wantDrawing();
#ifdef Q_OS_WIN
  QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
#endif
  // Leave the user's own settings alone
  QTemporaryDir settings;
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
  QStandardPaths::setTestModeEnabled(true);
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  const QString start = QDir::currentPath();
  QTemporaryDir work;
  QDir::setCurrent(work.path());
  QApplication app(argc, argv);
  settleDrawing();
  RhiTests tests;
  const int result = QTest::qExec(&tests, argc, argv);
  QDir::setCurrent(start);
  return result;
}

#include "rhi_tests.moc"
