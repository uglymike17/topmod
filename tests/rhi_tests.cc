// QRhi: Metal, the usual drawing on macOS, and with --qrhi Direct3D 11 on Windows and OpenGL
// on Linux. The "usual" drawing in this file is the one with OpenGL, on every system.
//
// Compares its pictures with those of the usual drawing (ShaderDrawing), of the same scene
// in another window: a window can only use one graphics API.
//
// "times" measures the drawing that TOPMOD_DRAWING says, in a window of its own: its time
// and the memory of the program.

#include <array>
#include <random>

#include <QtTest>
#include <QtWidgets>

#include <rhi/qrhi.h>

#include "drawing_choice.hh"
#include "drawing_compare.hh"
#include "MainWindow.hh"
#include "RhiSurface.hh"
#include "other_api.hh"
#include "rhi_holes.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif
#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#elif defined(Q_OS_MACOS)
#include <mach/mach.h>
#endif

// The memory that this program has, in MB, and the most that it had until now. That of a
// graphics card isn't in it on Windows.
struct Memory { double now = 0, most = 0; };
static Memory memoryOfProgram() {
  Memory m;
#ifdef Q_OS_WIN
  PROCESS_MEMORY_COUNTERS_EX all;
  if ( GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&all), sizeof(all)) )
    m = { double(all.PrivateUsage)/1048576, double(all.PeakPagefileUsage)/1048576 };
#elif defined(Q_OS_MACOS)
  task_vm_info_data_t all;
  mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
  if ( task_info(mach_task_self(), TASK_VM_INFO, reinterpret_cast<task_info_t>(&all), &count) == KERN_SUCCESS )
    m = { double(all.phys_footprint)/1048576, double(all.ledger_phys_footprint_peak)/1048576 };
#else
  QFile file("/proc/self/status");
  if ( file.open(QIODevice::ReadOnly) )
    for ( const QByteArray& line : file.readAll().split('\n') ) {
      if ( line.startsWith("VmRSS:") ) m.now = line.mid(6).simplified().split(' ')[0].toDouble()/1024;
      if ( line.startsWith("VmHWM:") ) m.most = line.mid(6).simplified().split(' ')[0].toDouble()/1024;
    }
#endif
  return m;
}

class Window : public MainWindow {
public:
  DLFLObject& mesh() { return object; }
};

// The same numbers on every system and each time, unlike rand()
static std::minstd_rand sameNumbers;
static int nextNumber() { return int(sameNumbers() >> 8); }

class RhiTests : public QObject {
  Q_OBJECT

  Window *window = NULL;
  GLWidget *view = NULL;       // the usual drawing
  QWidget *rhiWindow = NULL;
  GLWidget *rhiView = NULL;
  QTemporaryDir dir;
  int samplesOfProgram = 0;
  double leastWidth = 0.5, widthSteps = 0.125; // of the lines in this comparison
  double usualVertices = 0, usualMiddles = 0; // how wide they are
  struct { QColor vertex, edge, face; double vertexWidth = 0, edgeWidth = 0; } usualSelected;
  bool softwareApple = false;  // the usual drawing is on Apple's software OpenGL
  bool software = false;       // one of the two drawings is on a software renderer
  QString loaded, pictures;
  QImage lastTexture;
  qint64 toFirstPicture = 0;   // from before the window was made, in ms

  static RhiSurface& surfaceOf(GLWidget *of) { return *static_cast<RhiSurface*>(of->mSurface.get()); }
  RhiSurface& surface() { return surfaceOf(rhiView); }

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
    else if ( model == "repeated" ) open("repeated.obj", torus(16, 10));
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
  // As the menu loads it, so not again if it is the same
  void useTexture(const QImage& image) {
    if ( TexturedRenderer::texture.isValid() && image == lastTexture ) return;
    QVERIFY(image.save(dir.filePath("test.png")) && window->loadTexture(dir.filePath("test.png")));
    lastTexture = image;
  }
  // Where a place of the model is in a picture of the view
  QPoint pixelOf(const Vector3d& p, QSize size) {
    double all[4][4], proj[4][4], e[4], c[4];
    view->mCamera->getMatrices(view->width(), view->height(), all, proj);
    for ( int k = 0; k < 4; k++ ) e[k] = all[k][0]*p[0] + all[k][1]*p[1] + all[k][2]*p[2] + all[k][3];
    for ( int k = 0; k < 4; k++ ) c[k] = proj[k][0]*e[0] + proj[k][1]*e[1] + proj[k][2]*e[2] + proj[k][3]*e[3];
    return QPoint(qFloor((c[0]/c[3] + 1)/2*size.width()), qFloor((1 - c[1]/c[3])/2*size.height()));
  }
  // The texture alone, on black
  QImage textureAlone() {
    useRenderer(3);
    GeometryRenderer::instance()->drawWireframe = false;
    view->setViewportColor(Qt::black);
    return rhiPicture();
  }
  void openPlate(const QByteArray& text) {
    open("shape.obj", text);
    loaded = "shape";
    view->recomputeNormals();
  }
  void newPatches() { view->recomputePatches(); view->recomputeLighting(); }
  void useRenderer(int i) { QVERIFY(QMetaObject::invokeMethod(window, rendererSlots[i][1], Qt::DirectConnection)); }
  void plain(const QString& model) {
    GeometryRenderer *gr = GeometryRenderer::instance();
    gr->drawWireframe = true;
    gr->drawSilhouette = gr->drawVertices = gr->drawFaceCentroids = gr->drawFaceNormals = false;
    if ( DLFLRenderer::isReversed() ) view->toggleObjectOrientation();
    if ( gr->antialiasing ) view->toggleAntialiasing();
    view->mShowSelectionWindow = view->mShowHUD = view->showaxes = false;
    view->mShowFaceIDs = view->mShowVertexIDs = view->mShowEdgeIDs = view->mShowSelectedIDs = false;
    view->setRenderingEnabled(true);
    view->setViewportColor(Qt::white);
    view->setWireframeThickness(1);
    view->setVertexThickness(usualVertices);
    view->setFaceCentroidThickness(usualMiddles);
    window->mesh().tr.reset();
    view->mSelectedVertexColor = usualSelected.vertex; view->mSelectedEdgeColor = usualSelected.edge; view->mSelectedFaceColor = usualSelected.face;
    view->mSelectedVertexThickness = usualSelected.vertexWidth; view->mSelectedEdgeThickness = usualSelected.edgeWidth;
    load(model);
    lookFrom(Vector3d(10, 10, 10));
    useRenderer(2);
  }

  static void showAll() { GeometryRenderer *gr = GeometryRenderer::instance(); gr->drawVertices = gr->drawFaceNormals = gr->drawFaceCentroids = true; }
  template <class List> static typename List::value_type nth(List list, int n) {
    auto it = list.begin();
    std::advance(it, n % int(list.size()));
    return *it;
  }
  void select(bool vertices, bool edges, bool faces, bool corners) {
    DLFLObject& o = window->mesh();
    for ( int i : { 0, 3, 5 } ) {
      if ( vertices ) view->setSelectedVertex(nth(o.getVertexList(), 2*i));
      if ( edges ) view->setSelectedEdge(nth(o.getEdgeList(), 3*i));
      if ( faces ) view->setSelectedFace(nth(o.getFaceList(), 7*i));
      if ( corners ) view->setSelectedFaceVertex(nth(o.getFaceList(), 5*i)->front());
    }
  }
  // The axes at a vertex. Both views have them.
  void move(int axis) {
    view->getLocatorPtr()->setActiveVertex(nth(window->mesh().getVertexList(), 0));
    view->getLocatorPtr()->setSelectedAxis(axis);
    view->addToSelection(view->getLocatorPtr());
  }
  void stretch() {
    auto& m = window->mesh().tr.transform;
    m[0][3] = 0.3; m[1][3] = -0.4; m[0][0] = 1.3; m[2][2] = 0.6;
  }
  // The near plane goes through the model, or the view looks out of it
  void nearby(double part) {
    const Vector3d middle = view->mCamera->getCenter(), eye = view->mCamera->getEye();
    *view->mCamera = PerspCamera(middle + part*(eye - middle), middle, Vector3d(0, 1, 0));
  }

  struct Extra { const char *name; std::function<void()> show; };
  const QList<Extra> extras = {
    { "without edges", []() { GeometryRenderer::instance()->drawWireframe = false; } },
    { "vertices", []() { GeometryRenderer::instance()->drawVertices = true; } },
    { "normals", []() { GeometryRenderer::instance()->drawFaceNormals = true; } },
    { "middles of faces", []() { GeometryRenderer::instance()->drawFaceCentroids = true; } },
    { "silhouette", []() { GeometryRenderer::instance()->drawSilhouette = true; GeometryRenderer::instance()->drawWireframe = false; } },
    { "selected", [this]() { select(true, true, true, true); } },
    { "wide lines", [this]() { view->setWireframeThickness(3); } },
    // Edges and faces that the near plane cuts
    { "from nearby", [this]() { nearby(0.45); } },
    { "from inside", [this]() { nearby(0.12); } },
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
    { "smooth normals", [this]() { view->toggleAntialiasing(); GeometryRenderer::instance()->drawFaceNormals = true; } },
    { "all points, inside out", [this]() { showAll(); view->toggleObjectOrientation(); } },
    { "all points, moved and stretched", [this]() { showAll(); stretch(); } },
    { "all points, from nearby", [this]() { showAll(); nearby(0.45); } },
    { "all points, from inside", [this]() { showAll(); nearby(0.12); } },
    { "large points", [this]() { showAll(); view->setVertexThickness(23); view->setFaceCentroidThickness(12); } },
    { "inside out", [this]() { view->toggleObjectOrientation(); } },
    { "selected vertices", [this]() { select(true, false, false, false); } },
    { "selected edges", [this]() { select(false, true, false, false); } },
    { "selected faces", [this]() { select(false, false, true, false); } },
    { "selected corners", [this]() { select(false, false, false, true); } },
    { "selected, smooth", [this]() { view->toggleAntialiasing(); select(true, true, true, true); } },
    { "selected, all points and silhouette", [this]() { showAll(); GeometryRenderer::instance()->drawSilhouette = true; select(true, true, true, true); } },
    { "selected, from nearby", [this]() { select(true, true, true, true); nearby(0.45); } },
    { "selected, from inside", [this]() { select(true, true, true, true); nearby(0.12); } },
    // What is selected stays where the points of the model are, in both drawings
    { "selected, moved and stretched", [this]() { select(true, true, true, true); stretch(); } },
    { "selected, wide and in other colors", [this]() {
        select(true, true, true, true);
        view->mSelectedVertexColor = QColor(20, 160, 60); view->mSelectedEdgeColor = QColor(250, 120, 0); view->mSelectedFaceColor = QColor(60, 90, 250, 120);
        view->mSelectedVertexThickness = 17; view->mSelectedEdgeThickness = 6.3; } },
    { "selected, without the model", [this]() { select(true, true, true, true); view->setRenderingEnabled(false); } },
    { "a vertex that is moved", [this]() { move(1); } },
    { "a vertex that is moved, no axis chosen", [this]() { move(-1); } },
    { "a vertex that is moved, from inside", [this]() { move(2); nearby(0.12); } },
    { "a vertex that is moved, smooth", [this]() { move(0); view->toggleAntialiasing(); } },
    { "long axes", [this]() { view->showaxes = true; } },
    { "long axes, smooth", [this]() { view->showaxes = true; view->toggleAntialiasing(); } },
    { "long axes, from below, tilted", [this]() { view->showaxes = true; lookFrom(Vector3d(-7, -5, 6), Vector3d(0.4, 1, 0)); } },
    { "long axes, from far away", [this]() { view->showaxes = true; *view->mCamera = PerspCamera(Vector3d(40, 25, 30), Vector3d(0, 0, 0), Vector3d(0, 1, 0)); } },
    // An axis that begins behind the eye
    { "long axes, from inside", [this]() { view->showaxes = true; nearby(0.12); } },
    { "long axes, moved and stretched", [this]() { view->showaxes = true; stretch(); } },
    { "long axes, without the model", [this]() { view->showaxes = true; view->setRenderingEnabled(false); } },
    { "from nearby, without edges", [this]() { nearby(0.45); GeometryRenderer::instance()->drawWireframe = false; } },
    { "another background", [this]() { view->setViewportColor(QColor(90, 100, 140)); } },
    { "moved and stretched", [this]() { stretch(); } },
    { "without the model", [this]() { view->setRenderingEnabled(false); } },
  };

  // ---- Both pictures

  void showSame() {
    *rhiView->mCamera = *view->mCamera;
    rhiView->mViewportColor = view->mViewportColor;
    rhiView->renderObject = view->renderObject;
    rhiView->showaxes = view->showaxes;
    rhiView->mAntialiasing = view->mAntialiasing;
    rhiView->renderer = view->renderer;
    rhiView->patchObject = view->patchObject; // the window makes new ones for its view only
    rhiView->plight = view->plight; // and either view can make the patches
    rhiView->mSelectedVertexColor = view->mSelectedVertexColor;
    rhiView->mSelectedEdgeColor = view->mSelectedEdgeColor;
    rhiView->mSelectedFaceColor = view->mSelectedFaceColor;
    rhiView->mSelectedVertexThickness = view->mSelectedVertexThickness;
    rhiView->mSelectedEdgeThickness = view->mSelectedEdgeThickness;
    for ( auto flag : { &GLWidget::mShowHUD, &GLWidget::mShowFaceIDs, &GLWidget::mShowVertexIDs, &GLWidget::mShowEdgeIDs, &GLWidget::mShowSelectedIDs } )
      rhiView->*flag = view->*flag;
    for ( auto color : { &GLWidget::mVertexIDBgColor, &GLWidget::mEdgeIDBgColor, &GLWidget::mFaceIDBgColor } ) rhiView->*color = view->*color;
    for ( auto text : { &GLWidget::mModeString, &GLWidget::mRemeshingSchemeString, &GLWidget::mSelectionMaskString, &GLWidget::mExtrusionModeString } )
      rhiView->*text = view->*text;
    rhiView->mShowSelectionWindow = view->mShowSelectionWindow;
    rhiView->mSelectionWindowStartX = view->mSelectionWindowStartX;
    rhiView->mSelectionWindowStartY = view->mSelectionWindowStartY;
    if ( rhiView->size() != view->size() ) rhiView->setFixedSize(view->size());
  }
  QImage usualPicture() {
    view->setDrawing(NULL);
    QImage image = view->grabFramebuffer();
    // The colors as OpenGL drew them. Smooth lines leave its picture a bit transparent,
    // and converting it would divide the colors by that; QRhi's picture stays opaque.
    if ( image.format() == QImage::Format_ARGB32_Premultiplied ) image.reinterpretAsFormat(QImage::Format_RGB32);
    return image.convertToFormat(QImage::Format_RGB32);
  }
  // The usual drawing, upside down and turned back: the same picture, but for the places
  // in each pixel where OpenGL takes its samples, which are mirrored then. Direct3D and
  // Metal count y downwards, so theirs are at those places.
  QImage usualPictureMirrored() {
    view->mShaderDrawing.setUpsideDown(true);
    const QImage image = usualPicture();
    view->mShaderDrawing.setUpsideDown(false);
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
  static int changedPixels(const QImage& a, const QImage& b) {
    int n = 0;
    for ( int y = 0; y < a.height(); y++ )
      for ( int x = 0; x < a.width(); x++ ) n += a.pixel(x, y) != b.pixel(x, y);
    return n;
  }
  void keep(const QImage& a, const QImage& b) {
    if ( pictures.isEmpty() ) return;
    QString name = QString("qrhi-%1-%2-%3.png").arg(QTest::currentTestFunction(), QTest::currentDataTag() ? QTest::currentDataTag() : "").arg(view->devicePixelRatioF()*100);
    name.replace(QRegularExpression("[ ,:/]+"), "-");
    const QString file = QDir(pictures).filePath(name);
    if ( besides(a, b).save(file) ) qInfo("The usual picture, the one of QRhi, and where they differ: %s", qPrintable(file));
  }
  // One picture may differ a bit more in one box, on Microsoft's software renderer: 3.2,
  // from a single pixel. A graphics card, and every other picture, keeps to boxTolerance.
  // The lines on the curved patches lie almost on them, and a software renderer may round
  // the depth or the end of a line in another way than the other one: then up to three
  // pixels of a box differ, by up to 4.0. A line that is missing is more than 5, and lines
  // that are a bit fainter everywhere are found by linesOfPatchesInTotal().
  static constexpr double boxOfPatches = 5;
  bool showsPatches() const { return view->renderer->surface() == DLFLRenderer::Patches; }
  double boxAllowed() {
    if ( software && !softwareApple && showsPatches() ) return boxOfPatches;
    const bool here = QByteArray(QTest::currentTestFunction()) == "draws" && QByteArray(QTest::currentDataTag()) == "generated, lighted, from nearby"
      && view->devicePixelRatioF() == 1 && surface().rhi()->driverInfo().deviceName == "Microsoft Basic Render Driver";
    return here ? 4 : boxTolerance;
  }
  SeenFaces seenFaces(QSize picture) { return SeenFaces(window->mesh(), *view->mCamera, view->width(), view->height(), picture); }
  // Apple's software OpenGL leaves out pieces of faces that the near plane or the border of
  // the view cuts, as drawing_tests.cc knows too, and pieces of the edges on them. Metal has
  // all of them. In any scene, but only where the model shows that they are missing in the
  // usual picture: what QRhi leaves out is still wrong.
  //
  // It also draws some lines and borders of faces a pixel further to the side: then a box
  // may differ by so much, if the total of the lines is right.
  // With a texture, and no lines, that is the mean color of each face: see sameFaces().
  static constexpr double boxOnApple = 8;
  // For the lines on the curved patches, the model doesn't tell which of them are seen. These
  // rows aren't compared there, only the total of their lines. The two from nearby have a
  // small gap at the border of the view, but keep to the number of wrong pixels.
  static const QList<QByteArray>& notComparedOnApple() {
    static const QList<QByteArray> rows = { "holes, patch, normals", "generated, patch, normals",
      "colored, patch, from nearby, without edges", "colored, patch, all points, from nearby" };
    return rows;
  }
  SeenLines seenLines(QSize picture) {
    return SeenLines(window->mesh(), *view->mCamera, view->width(), view->height(), picture, view->mSelectedVertexThickness, view->mSelectedEdgeThickness);
  }
  std::vector<char> chosenFaces() {
    DLFLFacePtrArray faces;
    window->mesh().getFaces(faces);
    const DLFLFacePtrArray& chosen = window->mesh().sel_fptr_array;
    std::vector<char> is;
    for ( DLFLFacePtr f : faces ) is.push_back(std::find(chosen.begin(), chosen.end(), f) != chosen.end());
    return is;
  }
  // Draws without the numbers and the band that QPainter draws over all
  template <class Draw> auto withoutPainter(const Draw& draw) {
    const auto flags = { &GLWidget::mShowHUD, &GLWidget::mShowFaceIDs, &GLWidget::mShowVertexIDs, &GLWidget::mShowEdgeIDs, &GLWidget::mShowSelectedIDs };
    QList<bool> shown;
    for ( auto flag : flags ) { shown << view->*flag; view->*flag = false; }
    const auto result = draw();
    int i = 0;
    for ( auto flag : flags ) view->*flag = shown[i++];
    return result;
  }
  // Without lines, points and what is selected
  template <class Draw> auto onlyFaces(const Draw& draw) {
    DLFLObject& o = window->mesh();
    const auto chosen = std::tuple(o.sel_vptr_array, o.sel_eptr_array, o.sel_fptr_array, o.sel_fvptr_array);
    o.sel_vptr_array.clear(); o.sel_eptr_array.clear(); o.sel_fptr_array.clear(); o.sel_fvptr_array.clear();
    GeometryRenderer *gr = GeometryRenderer::instance();
    const bool middles = gr->drawFaceCentroids;
    gr->drawFaceCentroids = false;
    const auto result = withoutLines(draw);
    gr->drawFaceCentroids = middles;
    std::tie(o.sel_vptr_array, o.sel_eptr_array, o.sel_fptr_array, o.sel_fvptr_array) = chosen;
    return result;
  }
  // Each face in a color of its own, that the lighted renderer takes for its light
  static Vector3d colorOfFace(int number) { return Vector3d(20 + 12*(number % 16), 20 + 12*(number/16 % 16), 20 + 12*(number/256 % 16))/255; }
  template <class Draw> auto inNumbers(const Draw& draw) {
    std::vector<std::pair<DLFLFaceVertexPtr, RGBColor>> lights;
    DLFLFacePtrArray faces;
    window->mesh().getFaces(faces);
    for ( DLFLFacePtr f : faces ) {
      DLFLFaceVertexPtrArray corners;
      f->getCorners(corners);
      for ( DLFLFaceVertexPtr corner : corners ) lights.emplace_back(corner, corner->color);
    }
    GeometryRenderer *gr = GeometryRenderer::instance();
    const std::array<bool*, 6> flags = { &gr->useMaterial, &gr->useLighting, &gr->useColorable, &gr->useNormal, &gr->useTexture, &gr->useOutline };
    std::array<bool, 6> before;
    for ( size_t i = 0; i < flags.size(); i++ ) before[i] = *flags[i];
    std::array<double, 4> color;
    std::copy(gr->renderColor, gr->renderColor + 4, color.begin());
    const auto renderer = view->renderer;
    // This calculates the light again, so the colors come after it
    useRenderer(2);
    gr->useMaterial = false; // only the light
    int number = 0;
    for ( DLFLFacePtr f : faces ) {
      const Vector3d c = colorOfFace(number++);
      DLFLFaceVertexPtrArray corners;
      f->getCorners(corners);
      for ( DLFLFaceVertexPtr corner : corners ) corner->color = RGBColor(c[0], c[1], c[2]);
    }
    const auto result = draw();
    view->renderer = renderer;
    for ( const auto& [corner, light] : lights ) corner->color = light;
    for ( size_t i = 0; i < flags.size(); i++ ) *flags[i] = before[i];
    std::copy(color.begin(), color.end(), gr->renderColor);
    return result;
  }
  PicturesOfBoth picturesOfBoth() { return picturesOf([this]() { return std::pair(usualPictureAsRhi(), rhiPicture()); }); }
  template <class Both> PicturesOfBoth picturesOf(const Both& both) {
    PicturesOfBoth p;
    std::tie(p.usual, p.rhi) = withoutPainter(both);
    std::tie(p.usualFaces, p.rhiFaces) = withoutPainter([&]() { return onlyFaces(both); });
    std::tie(p.usualNumbers, p.rhiNumbers) = withoutPainter([&]() { return onlyFaces([&]() { return inNumbers(both); }); });
    return p;
  }
  struct Judged {
    LeftOut left;
    Difference rest;
    double box = boxTolerance, lines = 0; // the largest box that is allowed, and how far the lines are apart in all, in percent
    bool fine(double most) const { return !rest.tooMuch(box) && lines <= most; }
    QString text() const { return QString("the usual picture lacks faces at %1 pixels and lines at %2; and, only the first time, something at %3; without that: %4; the lines differ by %5% in all").arg(left.holes).arg(left.lines).arg(left.thisTime).arg(rest.text()).arg(lines, 0, 'f', 3); }
  };
  // The two pictures p.usual and p.rhi, or others of the same scene
  Judged judged(const QImage& a, const QImage& b, const PicturesOfBoth& p) {
    Judged j;
    j.left.pixels.resize(size_t(a.width())*a.height());
    j.left.ofFaces.resize(j.left.pixels.size());
    // The long axes go through the model, and are in all of these pictures
    const bool faces = view->renderer->surface() == DLFLRenderer::Faces && !view->showaxes;
    const SeenFaces seen = inNumbers([&]() { return seenFaces(p.usual.size()); }); // with those colors
    if ( faces ) {
      j.left = leftOutByUsual(p, seen, seenLines(p.usual.size()), chosenFaces(), view->mViewportColor.rgb());
    }
    if ( showsPatches() ) j.box = boxOfPatches;
    if ( showsTexture() && view->renderer->surface() == DLFLRenderer::Faces ) j.box = boxOnApple;
    const double usual = changeInAll(j.left.filled(p.usual, p.rhi), j.left.filled(p.usualFaces, p.rhiFaces, true)), here = changeInAll(p.rhi, p.rhiFaces);
    if ( usual >= fewLines || here >= fewLines ) { j.box = boxOnApple; j.lines = percentApart(usual, here); }
    if ( faces ) leftOutThisTime(j.left, a, b, p, seen, showsTexture());
    j.rest = comparePictures(j.left.filled(a, b), b);
    return j;
  }
  // Two pictures of the scene as it is now, or, if they are something else, always strictly
  void compare(const QImage& a, const QImage& b, bool ofScene = false) {
    const Difference d = comparePictures(a, b);
    const double box = boxAllowed();
    if ( softwareApple && ofScene && d.sameSize && QByteArray(QTest::currentTestFunction()) == "draws" && notComparedOnApple().contains(QTest::currentDataTag()) ) {
      qInfo("APPLE only the total of the lines is compared: %s", qPrintable(d.text()));
      if ( QByteArray(QTest::currentDataTag()).contains("from nearby") ) QVERIFY2(d.pixels <= d.allowed, qPrintable(d.text()));
      return;
    }
    if ( softwareApple && ofScene && d.sameSize && d.tooMuch() ) {
      const Judged j = judged(a, b, picturesOfBoth());
      qInfo("APPLE %s", qPrintable(j.text()));
      if ( !j.fine(linesApart()) ) keep(a, b);
      QVERIFY2(j.fine(linesApart()), qPrintable(j.text()));
      return;
    }
    if ( box != boxTolerance ) qInfo("a box may differ by up to %g here", box);
    if ( d.tooMuch(box) || qEnvironmentVariableIntValue("TOPMOD_ALL_PICTURES") ) keep(a, b);
    if ( d.pixels || d.boxes ) qInfo("%s", qPrintable(d.text()));
    QVERIFY2(!d.tooMuch(box), qPrintable(d.text()));
  }

  // As the graphics API of QRhi has its samples
  QImage usualPictureAsRhi() { return surface().rhi()->backend() == QRhi::OpenGLES2 ? usualPicture() : usualPictureMirrored(); }

  // ---- On software renderers only: they choose among the smaller sizes of a texture in
  // different ways. So there the pictures are compared with its full size, and with the
  // smaller ones the mean color of each face.
  // And the usual drawing gets the smaller sizes of QRhi, as in smallerSizes().
  template <class Draw> auto withSameSizes(const Draw& draw) {
    view->mShaderDrawing.setSmallerSizes(true);
    const auto result = draw();
    view->mShaderDrawing.setSmallerSizes(false);
    return result;
  }
  void onlyFullSize(bool on) { view->mShaderDrawing.setOnlyFullSize(on); surface().drawing().setOnlyFullSize(on); }
  static bool showsTexture() {
    return GeometryRenderer::instance()->useTexture && TexturedRenderer::texture.isValid();
  }
  static constexpr double faceTolerance = 3;
  // Only of faces with at least 16 by 16 pixels. In smaller ones a few pixels that are
  // chosen in another way count for too much: one of them was 4.5 apart, these 2.96 at most.
  static const int smallFace = 256;
  struct FaceMeans { int faces = 0; double worst = 0; int pixels = 0; };
  FaceMeans compareFaces(const QImage& a, const QImage& b, const std::vector<char>& leaveOut = {}) {
    struct Sum { int pixels = 0; double color[2][3] = { { 0, 0, 0 }, { 0, 0, 0 } }; };
    std::map<int, Sum> sums;
    const std::vector<int> face = seenFaces(a.size()).inFront();
    for ( int y = 0; y < a.height(); y++ )
      for ( int x = 0; x < a.width(); x++ ) {
        const int f = face[size_t(y)*a.width() + x];
        if ( f < 0 || (!leaveOut.empty() && leaveOut[size_t(y)*a.width() + x]) ) continue;
        Sum& s = sums[f];
        s.pixels++;
        int i = 0;
        for ( const QRgb c : { a.pixel(x, y), b.pixel(x, y) } ) { s.color[i][0] += qRed(c); s.color[i][1] += qGreen(c); s.color[i][2] += qBlue(c); i++; }
      }
    FaceMeans means;
    for ( const auto& [f, s] : sums ) {
      if ( s.pixels < smallFace ) continue;
      means.faces++;
      for ( int c = 0; c < 3; c++ ) {
        const double apart = std::abs(s.color[0][c] - s.color[1][c])/s.pixels;
        if ( apart > means.worst ) { means.worst = apart; means.pixels = s.pixels; }
      }
    }
    return means;
  }
  // For Apple's software OpenGL: the pixels where the usual picture lacks a face or a line,
  // and those at the border of a face, which can lie a pixel further to the side
  std::vector<char> notInsideFaces(const LeftOut& left, QSize size) {
    const std::vector<int> face = seenFaces(size).inFront();
    const int w = size.width(), h = size.height();
    std::vector<char> is(face.size());
    for ( int y = 0; y < h; y++ )
      for ( int x = 0; x < w; x++ ) {
        const size_t i = size_t(y)*w + x;
        is[i] = left.pixels[i] || left.ofFaces[i];
        for ( int dy = -1; dy <= 1; dy++ )
          for ( int dx = -1; dx <= 1; dx++ )
            if ( x + dx >= 0 && x + dx < w && y + dy >= 0 && y + dy < h && face[size_t(y + dy)*w + x + dx] != face[i] ) is[i] = 1;
      }
    return is;
  }
  void sameFaces(const QImage& a, const QImage& b) {
    QCOMPARE(b.size(), a.size());
    FaceMeans means = compareFaces(a, b);
    if ( softwareApple && means.worst > faceTolerance ) {
      qInfo("APPLE the mean colors of the faces differ by up to %.2f, with what the usual picture lacks", means.worst);
      const LeftOut left = withSameSizes([&]() { return judged(a, b, picturesOfBoth()).left; });
      means = compareFaces(a, b, notInsideFaces(left, a.size()));
    }
    qInfo("FACES the mean colors of %d faces differ by up to %.2f, on one of %d pixels", means.faces, means.worst, means.pixels);
    if ( means.worst > faceTolerance ) keep(a, b);
    QVERIFY2(means.worst <= faceTolerance, qPrintable(QString("the mean color of a face differs by %1").arg(means.worst)));
  }

  // ---- And there, how much the lines and points on the curved patches change a picture in
  // all, so that none may be missing or too thin
  // In percent. Measured with Microsoft's renderer and Mesa: up to 0.04. Apple's has its samples
  // at other places in a pixel than Metal, so there it is as in edgesInTotal(). One line in a
  // picture is 0.02 to 0.17, so it is the box that finds one that is missing, and this finds
  // what is a bit wrong everywhere.
  static constexpr double fewLines = 3*255*20;
  static constexpr double linesOnApple = 1;
  double linesApart() const { return softwareApple ? linesOnApple : 0.1; }
  static double changeInAll(const QImage& with, const QImage& without) {
    double sum = 0;
    for ( int y = 0; y < with.height(); y++ )
      for ( int x = 0; x < with.width(); x++ ) {
        const QRgb p = with.pixel(x, y), q = without.pixel(x, y);
        sum += std::abs(qRed(p) - qRed(q)) + std::abs(qGreen(p) - qGreen(q)) + std::abs(qBlue(p) - qBlue(q));
      }
    return sum;
  }
  static double percentApart(double a, double b) { return 100*std::abs(a - b)/qMax(a, 1.0); }
  template <class Draw> static auto withoutLines(const Draw& draw) {
    GeometryRenderer *gr = GeometryRenderer::instance();
    const std::array<bool*, 4> flags = { &gr->drawWireframe, &gr->drawSilhouette, &gr->drawVertices, &gr->drawFaceNormals };
    std::array<bool, 4> before;
    for ( size_t i = 0; i < flags.size(); i++ ) { before[i] = *flags[i]; *flags[i] = false; }
    const auto result = draw();
    for ( size_t i = 0; i < flags.size(); i++ ) *flags[i] = before[i];
    return result;
  }
  void linesOfPatchesInTotal() {
    // Both borders of the upright line of the cube are in the middle of a pixel there, and
    // Apple's software OpenGL draws both: 7 pixels. QRhi has the 6 that it is wide.
    if ( softwareApple && QByteArray(QTest::currentTestFunction()) == "draws" && QByteArray(QTest::currentDataTag()) == "cube, patch, silhouette" && view->devicePixelRatioF() == 1.5 ) return;
    const auto both = [this]() { return std::pair(usualPictureAsRhi(), rhiPicture()); };
    const auto [a, b] = withoutPainter(both);
    const auto [a0, b0] = withoutPainter([&]() { return withoutLines(both); });
    const double usual = changeInAll(a, a0), here = changeInAll(b, b0);
    if ( usual < fewLines && here < fewLines ) return; // none are shown
    qInfo("LINES in all, with QRhi they are %.3f%% %s", percentApart(usual, here), here < usual ? "less" : "more");
    if ( percentApart(usual, here) > linesApart() ) keep(a, b);
    QVERIFY2(percentApart(usual, here) <= linesApart(), qPrintable(QString("the lines on the patches differ by %1% in all").arg(percentApart(usual, here))));
  }

  // Both drawings of the scene as it is now. So many pixels must be drawn at least, -1 for
  // a thousandth of the picture.
  void drawsSame(int least = -1) {
    const QImage a = usualPicture(), b = rhiPicture();
    const int drawn = otherColors(a), few = least < 0 ? a.width()*a.height()/1000 : least;
    QVERIFY2(drawn > few, qPrintable(QString("%1 pixels are drawn").arg(drawn)));
    // Which of the two has its samples where this graphics API has them
    const bool sameSamples = surface().rhi()->backend() == QRhi::OpenGLES2;
    const QImage mirrored = usualPictureMirrored();
    const Difference plainly = comparePictures(a, b), inMirror = comparePictures(mirrored, b), itself = comparePictures(a, mirrored);
    qInfo("SAMPLES boxes that differ: %d as it is, %d mirrored; the usual drawing from itself mirrored: %d", plainly.boxes, inMirror.boxes, itself.boxes);
    const QImage& usual = sameSamples ? a : mirrored;
    if ( software && showsTexture() ) {
      sameFaces(withSameSizes([this]() { return usualPictureAsRhi(); }), b);
      if ( QTest::currentTestFailed() ) return;
      onlyFullSize(true);
      const QImage usualFull = usualPictureAsRhi(), full = rhiPicture();
      compare(usualFull, full, true);
      onlyFullSize(false);
      return;
    }
    compare(usual, b, true);
    if ( software && showsPatches() && !QTest::currentTestFailed() ) linesOfPatchesInTotal();
  }

  // A picture of QRhi without one of the faces, edges or vertices of the model
  template <class Element> QImage without(const std::list<Element>& all, Element one) {
    auto& list = const_cast<std::list<Element>&>(all); // of our own model
    const auto at = std::find(list.begin(), list.end(), one);
    const auto next = list.erase(at);
    const QImage image = rhiPicture();
    list.insert(next, one);
    return image;
  }

  void makeWindow() {
    window = new Window;
    view = window->getActive();
    window->resize(760, 640);
    window->move(20, 40);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QTRY_VERIFY(view->isValid());
    (void)view->grabFramebuffer();
  }

private slots:
  void initTestCase() {
    QTest::failOnWarning(QRegularExpression("QObject::connect"));
    QVERIFY(dir.isValid());
    pictures = qEnvironmentVariable("TOPMOD_PICTURES");
    if ( !pictures.isEmpty() ) QVERIFY(QDir().mkpath(pictures));
    QElapsedTimer sinceStart;
    sinceStart.start();
    makeWindow();
    if ( QTest::currentTestFailed() ) return;
    toFirstPicture = sinceStart.elapsed();
    if ( view->context() && drawingChoice().isEmpty() ) {
      // Apple's software OpenGL has its samples at other places in a pixel than Metal, so
      // the steps in a line differ. A single one is in the middle in both. The program
      // itself keeps several, and edgesInTotal() is for those: with TOPMOD_SAMPLES=4.
      // TOPMOD_SAMPLES=0 tries a single one elsewhere.
      view->makeCurrent();
      softwareApple = QByteArray(reinterpret_cast<const char*>(glGetString(GL_RENDERER))).contains("Apple Software");
      if ( qEnvironmentVariableIsSet("TOPMOD_SAMPLES") ? qEnvironmentVariableIntValue("TOPMOD_SAMPLES") == 0 : softwareApple ) {
        window->setModified(false);
        delete window;
        window = NULL;
        QSurfaceFormat format = QSurfaceFormat::defaultFormat();
        format.setSamples(0);
        QSurfaceFormat::setDefaultFormat(format);
        makeWindow();
        if ( QTest::currentTestFailed() ) return;
      }
    }
    usualVertices = DLFLRenderer::vertexThickness();
    usualMiddles = DLFLRenderer::faceCentroidThickness();
    usualSelected = { view->mSelectedVertexColor, view->mSelectedEdgeColor, view->mSelectedFaceColor, view->mSelectedVertexThickness, view->mSelectedEdgeThickness };
    window->mToolOptionsDockWidget->hide();
    // At 150% too, a whole number of pixels: OpenGL's view leaves out the part of a pixel
    // at the top, and QRhiWidget draws a whole one there
    QCoreApplication::processEvents();
    // The same size on every screen, also where the window doesn't fit on it: how a line or a
    // texture is rounded depends on its place. These are the sizes that GitHub's Mac and its
    // Windows have by themselves, so the limits were measured with them.
#ifdef Q_OS_MACOS
    const QSize usual(760, 524), at150(682, 324);
#else
    const QSize usual(760, 498), at150(684, 356);
#endif
    if ( view->devicePixelRatioF() == 1 ) view->setFixedSize(usual);
    else if ( view->devicePixelRatioF() == 1.5 ) view->setFixedSize(at150);
    else view->setFixedSize(view->width() & ~1, view->height() & ~1);
    QTRY_COMPARE(view->height() % 2, 0);
    QCoreApplication::processEvents();
    if ( view->context() ) {
      view->makeCurrent();
      qInfo("usual view: scale factor %g, %d by %d, OpenGL %s on %s", view->devicePixelRatioF(), view->width(), view->height(),
        reinterpret_cast<const char*>(glGetString(GL_VERSION)), reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
    }
    if ( !drawingChoice().isEmpty() ) return; // only "times" and "cubeColors"

    QVERIFY2(view->context()->format().profile() == QSurfaceFormat::CoreProfile, "the usual drawing needs a core profile");
    GLfloat widths[2] = { 0, 0 }, step = 0;
    GLint samples = 0;
    view->grabFramebuffer(); // and its framebuffer is there
    view->makeCurrent();
    const QByteArray usualDevice(reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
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
    QTRY_VERIFY(surface().rhi());
    const QRhiDriverInfo device = surface().rhi()->driverInfo();
    software = device.deviceType == QRhiDriverInfo::CpuDevice;
    for ( const char *name : { "llvmpipe", "softpipe", "Basic Render", "Software", "SwiftShader" } ) software = software || usualDevice.contains(name) || device.deviceName.contains(name);
    qInfo("%s", software ? "a software renderer: textures are compared in their full size and by the mean color of each face, and the lines of patches in total too" : "no software renderer: the usual limits for all pictures");

    // The usual drawing takes the least width of a line and its steps from this OpenGL.
    // The comparison is about how lines are drawn, so both get the same here.
    const double least = widths[0] > 0 && widths[1] > 1 ? widths[0] : 0.5, steps = step > 0 && step <= 0.5f ? step : 0.125;
    qInfo("lines: from %g wide, in steps of %g; the program with --qrhi has 0.5 and 0.125. OpenGL says: from %g to %g, in steps of %g",
      least, steps, widths[0], widths[1], step);
    leastWidth = least; widthSteps = steps;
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
    for ( const char *name : { "faces.vert", "faces.frag", "faces_textured.vert", "faces_textured.frag",
        "lines.vert", "lines.frag", "lines_textured.vert", "lines_textured.frag", "dots.vert", "dots_textured.vert", "patches.vert", "lines_patches.vert", "dots_patches.vert", "overlay.vert", "overlay.frag" } ) {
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
    // These share their textures, and the Direct3D of Qt doesn't bind them again if only the
    // pipeline changes. So they must have the same numbers there.
    const auto numbers = [](const char *name) {
      QFile file(QString(":/shaders/%1.qsb").arg(name));
      QShader::NativeResourceBindingMap all;
      if ( !file.open(QIODevice::ReadOnly) ) return all;
      const QShader shader = QShader::fromSerialized(file.readAll());
      for ( const QShaderKey& key : shader.availableShaders() )
        if ( key.source() == QShader::DxbcShader || key.source() == QShader::HlslShader ) all = shader.nativeResourceBindingMap(key);
      all.remove(0); // the values
      return all;
    };
    QCOMPARE(numbers("faces_textured.frag"), numbers("lines_textured.frag"));
#ifdef Q_OS_WIN
    QCOMPARE(int(numbers("faces_textured.frag").size()), 4);
#endif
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
#ifdef Q_OS_MACOS
    QVERIFY(said->text().contains("Start it with --opengl."));
#else
    QVERIFY(said->text().contains("Start it without --qrhi."));
#endif
    QCOMPARE(said->geometry(), broken.rect());
  }

  void draws_data() {
    QTest::addColumn<QString>("model");
    QTest::addColumn<int>("renderer");
    QTest::addColumn<QString>("extra");
    const auto row = [](const QString& model, int renderer, const QString& extra) {
      QTest::newRow(qPrintable(model + ", " + rendererSlots[renderer][0] + (extra.isEmpty() ? "" : ", " + extra))) << model << renderer << extra;
    };
    for ( const QString& model : models ) {
      for ( int r = 0; r < 7; r++ ) row(model, r, QString());
      for ( const Extra& e : std::as_const(extras) ) row(model, 2, e.name);
    }
    for ( const Extra& e : std::as_const(once) ) row("colored", 2, e.name);
    // Its texture is repeated on the model, and goes on from face to face
    for ( const char *extra : { "", "without edges", "from nearby", "from inside", "from below, tilted", "from far away", "smooth lines", "inside out",
        "moved and stretched", "selected", "all points, from nearby" } ) row("repeated", 3, extra);
    row("repeated", 4, "from nearby");
    // The curved patches. Their lines lie almost on them: from nearby, single pixels of a
    // line, 1 to 12 in a picture, are in front in one drawing and behind in the other, as
    // the graphics APIs round the depth in other ways. So that view is without lines, and
    // nothing has all points, moved and stretched, where a middle was behind them like that.
    for ( const char *extra : { "without edges", "vertices", "normals", "middles of faces", "silhouette", "selected", "wide lines", "from nearby, without edges", "from inside",
        "from below, tilted", "from far away", "smooth lines", "smooth normals", "inside out", "moved and stretched", "all points, inside out",
        "all points, from nearby", "all points, from inside", "large points", "selected, all points and silhouette",
        "without the model" } ) row("colored", 5, extra);
    for ( const char *model : { "cube", "holes", "generated" } ) for ( const char *extra : { "vertices", "normals", "silhouette", "from nearby, without edges" } ) row(model, 5, extra);
  }
  void draws() {
    QFETCH(QString, model);
    QFETCH(int, renderer);
    QFETCH(QString, extra);
    useTexture(texture());
    plain(model);
    useRenderer(renderer);
    for ( const Extra& e : extras + once ) if ( extra == e.name ) e.show();
    if ( renderer == 5 ) newPatches();
    drawsSame(extra == "without the model" || extra.endsWith("from far away") ? 100 : -1);
  }
  // The curved patches follow each change, and may need more than one texture
  void patchChanges() {
    plain("colored");
    const auto again = qScopeGuard([this]() { loaded.clear(); surface().drawing().setLargestTexture(0); });
    DLFLObject& o = window->mesh();
    GeometryRenderer *gr = GeometryRenderer::instance();
    useRenderer(5);
    newPatches();
    QImage last = rhiPicture();
    const auto changed = [&](const char *what) {
      if ( QTest::currentTestFailed() ) return;
      const QImage now = rhiPicture();
      QVERIFY2(now != last, what);
      last = now;
      drawsSame();
      QVERIFY2(!QTest::currentTestFailed(), what);
    };
    drawsSame();
    gr->drawFaceNormals = true; changed("normals");
    gr->drawFaceNormals = false; changed("no normals");
    gr->drawFaceNormals = gr->drawVertices = true; changed("normals and points");
    DLFLVertexPtr nearest = NULL;
    for ( auto v = o.beginVertex(); v != o.endVertex(); ++v )
      if ( !nearest || norm((*v)->coords - view->mCamera->getEye()) < norm(nearest->coords - view->mCamera->getEye()) ) nearest = *v;
    nearest->coords += Vector3d(0.3, 0.7, 0); o.computeNormals(); newPatches(); changed("a vertex that has moved");
    // Its own painting makes them too, when they are only marked as old
    view->recomputePatches();
    QVERIFY(view->patchObject->isOld());
    const QImage made = rhiPicture();
    QVERIFY(!view->patchObject->isOld());
    // A driver may draw the same numbers a step brighter or darker the second time
    int most = 0;
    for ( int y = 0; y < made.height(); y++ ) for ( int x = 0; x < made.width(); x++ ) {
      const QRgb a = made.pixel(x, y), b = last.pixel(x, y);
      most = std::max({ most, std::abs(qRed(a) - qRed(b)), std::abs(qGreen(a) - qGreen(b)), std::abs(qBlue(a) - qBlue(b)) });
    }
    QVERIFY2(most <= 2, qPrintable(QString("a color differs by %1").arg(most)));
    DLFL::deleteEdge(&o, nearest->getFaceVertexList().front()->getEdgePtr()); newPatches(); changed("an edge less");
    QCOMPARE(surface().drawing().texturesOfPatches(), 1);
    // 4 patches across and 64 below each other
    surface().drawing().setLargestTexture(64);
    nearest->coords -= Vector3d(0.3, 0.2, 0); newPatches(); changed("several textures");
    qInfo("%d textures", surface().drawing().texturesOfPatches());
    QVERIFY(surface().drawing().texturesOfPatches() > 1);
    // Another renderer, another model and back
    useRenderer(2); changed("no patches");
    QCOMPARE(surface().drawing().texturesOfPatches(), 0);
    surface().drawing().setLargestTexture(0);
    plain("cube"); useRenderer(5); newPatches(); changed("another model");
  }
  // Faces of one corner and of two are points and lines
  void fewCorners_data() {
    QTest::addColumn<int>("renderer");
    for ( int r = 0; r < 7; r++ ) QTest::newRow(rendererSlots[r][0]) << r;
  }
  void fewCorners() {
    QFETCH(int, renderer);
    useTexture(texture());
    plain("cube");
    const auto again = qScopeGuard([this]() { loaded.clear(); });
    DLFLObject& o = window->mesh();
    o.createPointSphere(Vector3d(1.8, 1.2, 0));
    DLFLFaceVertexPtr a = o.createPointSphere(Vector3d(-2, 0.5, 1)), b = o.createPointSphere(Vector3d(0, 2, 1));
    DLFL::insertEdge(&o, a, b);
    // One end that is red and one that is green: the colors between them count too, on a
    // line that comes towards the eye
    DLFLFaceVertexPtr c = o.createPointSphere(Vector3d(-3, -1, -4)), d = o.createPointSphere(Vector3d(1.5, 0, 4));
    DLFL::insertEdge(&o, c, d);
    view->recomputeNormals();
    for ( auto f = o.beginFace(); f != o.endFace(); ++f ) {
      if ( (*f)->size() != 2 ) continue;
      (*f)->front()->color = RGBColor(0.9, 0.1, 0.1);
      (*f)->front()->next()->color = RGBColor(0.1, 0.8, 0.1);
      // And places in the texture, which is repeated on one of the lines
      (*f)->front()->next()->texcoord = Vector2d((*f)->front()->vertex == c->vertex || (*f)->front()->vertex == d->vertex ? 2.5 : 1, 1);
    }
    useRenderer(renderer);
    if ( renderer == 5 ) newPatches();
    drawsSame();
    if ( QTest::currentTestFailed() ) return;
    for ( auto f = o.beginFace(); f != o.endFace(); ++f ) if ( (*f)->size() < 3 ) view->setSelectedFace(*f);
    drawsSame();
    view->clearSelected();
  }

  // The small axes at the bottom left: red to the right for x, blue upwards for y and green
  // for z, over all else
  void smallAxes() {
    plain("cube");
    view->setRenderingEnabled(false);
    lookFrom(Vector3d(0, 0, 10));
    const double ratio = view->devicePixelRatioF();
    const auto colorAt = [&](const QImage& image, double x, double y) { // from the bottom left, as parts of their square
      std::array<int, 3> most = { 255, 255, 255 };
      for ( int dy = -2; dy <= 2; dy++ )
        for ( int dx = -2; dx <= 2; dx++ ) {
          const QRgb c = image.pixel(int((10 + 50*x)*ratio) + dx, image.height() - 1 - int((10 + 50*y)*ratio) + dy);
          if ( qRed(c) + qGreen(c) + qBlue(c) < most[0] + most[1] + most[2] ) most = { qRed(c), qGreen(c), qBlue(c) };
        }
      return most;
    };
    for ( bool smooth : { false, true } ) {
      if ( smooth ) view->toggleAntialiasing();
      const QImage image = rhiPicture();
      const auto x = colorAt(image, 0.75, 0.5), y = colorAt(image, 0.5, 0.75);
      QVERIFY2(x[0] > x[2] + 60 && x[0] > x[1] + 60, qPrintable(QString("x is %1 %2 %3").arg(x[0]).arg(x[1]).arg(x[2])));
      QVERIFY2(y[2] > y[0] + 60 && y[2] > y[1] + 60, qPrintable(QString("y is %1 %2 %3").arg(y[0]).arg(y[1]).arg(y[2])));
      drawsSame(20);
    }
    // They are over the model, here a face that fills the view
    plain("cube");
    double front = 0;
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) front = std::max(front, (*v)->coords[2]);
    *view->mCamera = PerspCamera(Vector3d(0, 0, 1.3*front), Vector3d(0, 0, 0), Vector3d(0, 1, 0));
    drawsSame(20); // counted from the color of the face
    if ( QTest::currentTestFailed() ) return;
    const QImage filled = rhiPicture();
    for ( const QPoint& p : { QPoint(2, 2), QPoint(filled.width() - 3, 2), QPoint(2, filled.height() - 3) } ) QVERIFY(qBlue(filled.pixel(p)) < 250);
    // And over what QPainter draws, such as the band with the numbers
    view->mShowHUD = true;
    const int size = int(70*ratio);
    const QImage a = usualPicture(), b = rhiPicture();
    const QRect corner(0, a.height() - size, size, size);
    compare(a.copy(corner), b.copy(corner));
    view->mShowHUD = false;
  }

  // Before the first texture, the textured renderers show nothing of the model, but what is
  // selected and the axes
  void withoutTexture() {
    if ( TexturedRenderer::texture.isValid() ) QSKIP("a test before it has loaded one: this one goes by itself");
    plain("cube");
    for ( int renderer : { 3, 4 } ) {
      useRenderer(renderer);
      QVERIFY(otherColors(rhiPicture()) < 3000);
      drawsSame(20);
      select(true, true, false, false);
      view->showaxes = true;
      drawsSame();
      view->showaxes = false;
      view->clearSelected();
      if ( QTest::currentTestFailed() ) return;
    }
  }

  // The picture is at its place on each face, and neither upside down nor mirrored: its
  // four corners have different colors
  void showsPictures_data() {
    QTest::addColumn<QString>("shape");
    QTest::addColumn<QString>("tool");
    for ( const char *shape : { "cube", "triangle", "twelve corners", "holes" } )
      for ( const char *tool : { "none", "assignWholePictures", "assignPictureAround", "assignTileTexCoords" } )
        QTest::newRow(qPrintable(QString("%1, %2").arg(shape, tool))) << shape << tool;
    QTest::newRow("coordinates of a file") << "square" << "file";
  }
  void showsPictures() {
    QFETCH(QString, shape);
    QFETCH(QString, tool);
    const auto again = qScopeGuard([this]() { loaded.clear(); });
    useTexture(quarters(64));
    plain(shape == "holes" ? "joined" : "cube");
    const bool cube = shape == "cube", holes = shape == "holes";
    if ( !cube && !holes ) openPlate(plate(outlineOf(shape), tool == "file" ? QList<QPointF>{ { 1, 0 }, { 1, 1 }, { 0, 1 }, { 0, 0 } } : QList<QPointF>()));
    if ( tool.startsWith("assign") ) QVERIFY(QMetaObject::invokeMethod(window, qPrintable(tool), Qt::DirectConnection));
    if ( tool == "assignTileTexCoords" ) {
      sameNumbers.seed(10); // tiles that differ much beside the hollows, see below
      window->mesh().assignTileTexCoords(2, nextNumber);
    }
    QList<QPointF> places = { { 0.2, 0.2 }, { 0.8, 0.2 }, { 0.2, 0.8 }, { 0.8, 0.8 } };
    if ( shape == "triangle" ) places = { { 0.1, 0.05 }, { 0.9, 0.05 }, { 0.4, 0.6 }, { 0.6, 0.6 }, { 0.35, 0.4 } };
    if ( holes ) places = { { 0.03, 0.05 }, { 0.97, 0.05 }, { 0.03, 0.95 }, { 0.97, 0.95 }, { 0.45, 0.8 }, { 0.6, 0.8 } };
    const std::pair<Vector3d, Vector3d> directions[] = { { Vector3d(0, 0, 10), Vector3d(0, 1, 0) }, { Vector3d(0, 0, -10), Vector3d(0, 1, 0) }, { Vector3d(10, 0, 0), Vector3d(0, 1, 0) },
      { Vector3d(-10, 0, 0), Vector3d(0, 1, 0) }, { Vector3d(0, 10, 0), Vector3d(0, 0, -1) }, { Vector3d(0, -10, 0), Vector3d(0, 0, 1) } };
    for ( int n = 0; n < (cube ? 6 : 1); n++ ) {
      lookFrom(directions[n].first, directions[n].second);
      if ( holes ) {
        // From straight in front, an edge of a hollow goes exactly through the middle of a
        // column of pixels, in the size that the view has on macOS at 150%. Which face has
        // them then is a matter of the last digit: the one to the right of it with Metal and
        // Direct3D, as their rule says, and the one to the left with Apple's software
        // OpenGL, as OpenGL has no rule for it. With some tiles that was a difference of
        // 243 pixels. From here, no edge is that near to the middle of a pixel.
        const Vector3d aside(0.03, -0.005, 0);
        *view->mCamera = PerspCamera(view->mCamera->getEye() + aside, view->mCamera->getCenter() + aside, directions[n].second);
      }
      const QImage image = textureAlone();
      drawsSame();
      if ( QTest::currentTestFailed() ) return;
      if ( tool == "assignTileTexCoords" ) continue; // parts of the picture, in turns by chance
      // The face in front, as it is on the screen
      const Vector3d eye = normalized(view->mCamera->getEye() - view->mCamera->getCenter());
      double nearest = -1e9;
      for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) nearest = qMax(nearest, (*v)->coords*eye);
      if ( holes ) nearest = 1; // the box stands on it
      QRect face;
      for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v )
        if ( std::fabs((*v)->coords*eye - nearest) < 1e-6 ) face |= QRect(pixelOf((*v)->coords, image.size()), QSize(1, 1));
      QVERIFY(face.width() > 100 && image.rect().contains(face));
      for ( const QPointF& p : places ) {
        const QPoint at(face.left() + qRound(p.x()*face.width()), face.bottom() - qRound(p.y()*face.height()));
        QVERIFY2(sameShade(image.pixel(at), quarter(p.x(), p.y())), qPrintable(QString("direction %1: %2 at %3, %4 instead of %5").arg(n)
          .arg(QColor(image.pixel(at)).name()).arg(p.x()).arg(p.y()).arg(QColor(quarter(p.x(), p.y())).name())));
      }
    }
  }

  // Its left half is red and its right half blue: no blue may show at the left border of a
  // face and no red at the right one, however often the picture is repeated
  void pictureBorders_data() {
    QTest::addColumn<int>("size");
    QTest::addColumn<double>("from"); // the texture coordinate at the left; without any for 9
    QTest::addColumn<int>("times");   // how often the picture is on the face
    for ( int size : { 16, 1024 } ) {
      QTest::addRow("%d pixels", size) << size << 9.0 << 1;
      for ( double from : { 0.0, -1.0, 3.0 } ) QTest::addRow("%d pixels, from %g", size, from) << size << from << 1;
      QTest::addRow("%d pixels, three times", size) << size << -1.0 << 3;
    }
  }
  void pictureBorders() {
    QFETCH(int, size);
    QFETCH(double, from);
    QFETCH(int, times);
    const auto again = qScopeGuard([this]() { loaded.clear(); });
    QImage image(size, size, QImage::Format_RGB32);
    for ( int y = 0; y < size; y++ ) for ( int x = 0; x < size; x++ ) image.setPixel(x, y, x < size/2 ? qRgb(250, 0, 0) : qRgb(0, 0, 250));
    useTexture(image);
    plain("cube");
    const double to = from + times;
    openPlate(plate(outlineOf("square"), from == 9 ? QList<QPointF>() : QList<QPointF>{ { to, 0 }, { to, 1 }, { from, 1 }, { from, 0 } }));
    for ( double distance : { 6.0, 6.13, 9.7 } ) {
      *view->mCamera = PerspCamera(Vector3d(0, 0, distance), Vector3d(0, 0, 0), Vector3d(0, 1, 0));
      const QImage shown = textureAlone();
      const int left = pixelOf(Vector3d(-1.5, 0, 0.5), shown.size()).x(), right = pixelOf(Vector3d(1.5, 0, 0.5), shown.size()).x();
      const int top = pixelOf(Vector3d(0, 0.9, 0.5), shown.size()).y(), bottom = pixelOf(Vector3d(0, -0.9, 0.5), shown.size()).y();
      QVERIFY(left > 2 && right < shown.width() - 3 && right - left > 60 && bottom - top > 40);
      for ( int y = top; y < bottom; y++ ) {
        // Where the picture is repeated on a face, its edges mix there, in both drawings
        for ( int x = -2; x < 8 && times == 1; x++ ) {
          QVERIFY2(qBlue(shown.pixel(left + x, y)) < 6, qPrintable(QString("blue at the left, %1, %2").arg(x).arg(y)));
          QVERIFY2(qRed(shown.pixel(right - x, y)) < 6, qPrintable(QString("red at the right, %1, %2").arg(x).arg(y)));
        }
        if ( times == 1 ) QVERIFY(qRed(shown.pixel(left + 4, y)) > 240 && qBlue(shown.pixel(right - 4, y)) > 240);
      }
      int changes = 0;
      for ( int x = left + 4; x < right - 4; x++ ) changes += (qRed(shown.pixel(x, top)) > 125) != (qRed(shown.pixel(x + 1, top)) > 125);
      QCOMPARE(changes, 2*times - 1);
      drawsSame();
      if ( QTest::currentTestFailed() ) return;
    }
  }

  void pictureSizes() {
    const auto again = qScopeGuard([this]() { loaded.clear(); });
    plain("cube");
    openPlate(plate(outlineOf("square")));
    const auto inside = [&](const QImage& shown) {
      return QRect(pixelOf(Vector3d(-1.4, 0.9, 0.5), shown.size()), pixelOf(Vector3d(1.4, -0.9, 0.5), shown.size()));
    };
    // Black and white pixels, much smaller than those of the screen, are gray
    QImage fine(2048, 2048, QImage::Format_RGB32);
    for ( int y = 0; y < 2048; y++ ) for ( int x = 0; x < 2048; x++ ) fine.setPixel(x, y, (x + y) % 2 ? qRgb(255, 255, 255) : qRgb(0, 0, 0));
    useTexture(fine);
    *view->mCamera = PerspCamera(Vector3d(0, 0, 7), Vector3d(0, 0, 0), Vector3d(0, 1, 0));
    QImage shown = textureAlone();
    QRect r = inside(shown);
    QVERIFY(r.width() > 100 && r.width() < 1000);
    for ( int y = r.top(); y <= r.bottom(); y++ )
      for ( int x = r.left(); x <= r.right(); x++ )
        QVERIFY2(sameShade(shown.pixel(x, y), qRgb(127, 127, 127), 12), qPrintable(QString("smaller: %1").arg(QColor(shown.pixel(x, y)).name())));
    // Shown larger, there are no colors between those of the picture, but in one pixel
    // where the border of two of them goes through it
    useTexture(quarters(8));
    shown = textureAlone();
    r = inside(shown);
    const auto known = [&](int x, int y) {
      for ( double u : { 0.2, 0.8 } ) for ( double v : { 0.2, 0.8 } ) if ( sameShade(shown.pixel(x, y), quarter(u, v)) ) return true;
      return false;
    };
    int between = 0;
    for ( int y = r.top(); y <= r.bottom(); y++ )
      for ( int x = r.left(); x <= r.right(); x++ )
        between += !known(x, y) && !(known(x - 1, y) && known(x + 1, y)) && !(known(x, y - 1) && known(x, y + 1));
    QVERIFY2(between <= 1, qPrintable(QString("larger: %1 pixels between two colors").arg(between)));
    drawsSame();
  }

  // Each pixel of a smaller size is the mean of those that it stands for
  void calculatesSmallerSizes() {
    QImage image(5, 6, QImage::Format_RGBA8888);
    for ( int y = 0; y < 6; y++ ) for ( int x = 0; x < 5; x++ ) image.setPixelColor(x, y, QColor(50*x, 40*y, x == 4 ? 250 : 0, 255 - 40*x));
    const std::vector<QImage> smaller = Texture::smallerSizes(image);
    QCOMPARE(int(smaller.size()), 2);
    QCOMPARE(smaller[0].size(), QSize(2, 3));
    QCOMPARE(smaller[1].size(), QSize(1, 1));
    // Two and a half pixels each, of 0, 50, 100, 150 and 200: 0.4*0 + 0.4*50 + 0.2*100
    for ( int y = 0; y < 3; y++ ) {
      QCOMPARE(smaller[0].pixelColor(0, y), QColor(40, 80*y + 20, 0, 223));
      QCOMPARE(smaller[0].pixelColor(1, y), QColor(160, 80*y + 20, 100, 127));
    }
    QCOMPARE(smaller[1].pixelColor(0, 0), QColor(100, 100, 50, 175));
    QCOMPARE(int(Texture::smallerSizes(QImage(1, 1, QImage::Format_RGB32)).size()), 0);
    QCOMPARE(int(Texture::smallerSizes(QImage(1, 1000, QImage::Format_RGB32)).size()), 9);
  }

  // Pictures of all kinds of sizes, from near and from far. OpenGL makes the smaller sizes
  // itself, in the way of its driver: that of NVIDIA moves some by a pixel. So the usual
  // drawing gets those of QRhi here, and its own only where the width and the height are
  // powers of two and there is but one way.
  void smallerSizes_data() {
    QTest::addColumn<QSize>("size");
    for ( const QSize& size : { QSize(1, 1), QSize(3, 2), QSize(64, 64), QSize(100, 75), QSize(257, 513), QSize(1024, 16), QSize(1023, 767), QSize(1920, 1080) } )
      QTest::addRow("%d by %d", size.width(), size.height()) << size;
  }
  void smallerSizes() {
    QFETCH(QSize, size);
    QImage image(size, QImage::Format_RGB32);
    for ( int y = 0; y < size.height(); y++ )
      for ( int x = 0; x < size.width(); x++ )
        image.setPixel(x, y, x < size.width()/7 || y < size.height()/9 ? qRgb(240, 240, 40) : (x/5 + y/5) % 2 ? qRgb(200*x/size.width() + 50, 40, 90) : qRgb(30, 200*y/size.height() + 50, 180));
    useTexture(image);
    const auto again = qScopeGuard([this]() { view->mShaderDrawing.setSmallerSizes(false); });
    const bool oneWay = qPopulationCount(uint(size.width())) == 1 && qPopulationCount(uint(size.height())) == 1;
    for ( const char *model : { "repeated", "cube" } ) {
      plain(model);
      useRenderer(3);
      GeometryRenderer::instance()->drawWireframe = false;
      for ( double part : { 1.0, 0.4, 3.0, 12.0 } ) {
        lookFrom(Vector3d(10, 10, 10));
        nearby(part);
        view->mShaderDrawing.setSmallerSizes(true);
        drawsSame(20);
        view->mShaderDrawing.setSmallerSizes(false);
        if ( oneWay && !software && !QTest::currentTestFailed() ) drawsSame(20);
        if ( !oneWay ) {
          const Difference d = comparePictures(usualPicture(), rhiPicture());
          if ( d.tooMuch() ) qInfo("SIZES %s, %g times as far away, with the smaller sizes of this OpenGL: %s", model, part, qPrintable(d.text()));
        }
        if ( QTest::currentTestFailed() ) { qInfo("%s, %g times as far away", model, part); return; }
      }
    }
  }

  // Another texture while the model shows, also one of the same size, is in the next picture
  void textureChanges() {
    useTexture(texture());
    plain("repeated");
    useRenderer(3);
    QImage last = rhiPicture();
    for ( const QImage& next : { quarters(64), texture(), quarters(200), quarters(64).convertToFormat(QImage::Format_Grayscale8) } ) {
      const auto number = TexturedRenderer::texture.number();
      useTexture(next);
      QCOMPARE(TexturedRenderer::texture.number(), number + 1);
      QCOMPARE(TexturedRenderer::texture.id(), 0u); // OpenGL doesn't have it
      const QImage now = rhiPicture();
      QVERIFY(now != last);
      last = now;
      drawsSame();
      if ( QTest::currentTestFailed() ) return;
      // Only turned, and with the other renderer that shows it
      view->zoomIn();
      useRenderer(4);
      drawsSame();
      useRenderer(3);
    }
    // One that is partly transparent: the background shows through it
    QImage clear = quarters(64).convertToFormat(QImage::Format_ARGB32);
    for ( int y = 0; y < 64; y++ ) for ( int x = 0; x < 64; x++ ) if ( (x/8 + y/8) % 2 ) clear.setPixelColor(x, y, QColor(20, 40, 200, 90));
    useTexture(clear);
    drawsSame();
  }

  // A picture larger than the graphics device allows is made smaller
  void hugePicture_data() {
    QTest::addColumn<bool>("wide");
    QTest::newRow("too wide") << true;
    QTest::newRow("too high") << false;
  }
  void hugePicture() {
    QFETCH(bool, wide);
    const int most = surface().rhi()->resourceLimit(QRhi::TextureSizeMax);
    qInfo("the graphics device allows %d pixels", most);
    const int large = most + most/8, narrow = 48;
    // Only along its length: the pixels across are more than those of the screen
    const auto shade = [large](double at) { return at < large/2 ? qRgb(220, 30, 30) : qRgb(40, 50, 230); };
    QImage image(wide ? large : narrow, wide ? narrow : large, QImage::Format_RGB32);
    for ( int y = 0; y < image.height(); y++ )
      for ( int x = 0; x < image.width(); x++ ) image.setPixel(x, y, shade((wide ? x : y) + 0.5));
    const auto again = qScopeGuard([this]() { loaded.clear(); });
    useTexture(image);
    plain("cube");
    lookFrom(Vector3d(0, 0, 10));
    const QImage shown = textureAlone();
    double front = 0;
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) front = std::max(front, (*v)->coords[2]);
    for ( double u : { 0.2, 0.8 } )
      for ( double v : { 0.2, 0.8 } )
        QVERIFY2(sameShade(shown.pixel(pixelOf(Vector3d((2*u - 1)*front, (2*v - 1)*front, front), shown.size())), shade((wide ? u : 1 - v)*large)), qPrintable(QString("%1, %2: %3").arg(u).arg(v)
          .arg(QColor(shown.pixel(pixelOf(Vector3d((2*u - 1)*front, (2*v - 1)*front, front), shown.size()))).name())));
    view->mShaderDrawing.setSmallerSizes(true);
    drawsSame();
    view->mShaderDrawing.setSmallerSizes(false);
  }

  // Whether a vertex is in the picture, not at its border, and no face is in front of it
  bool isSeen(DLFLVertexPtr v, QSize size, const std::vector<int>& faceAt) {
    const QPoint p = pixelOf(v->coords, size);
    if ( !QRect(QPoint(), size).adjusted(20, 20, -20, -20).contains(p) ) return false;
    DLFLFacePtrArray faces;
    window->mesh().getFaces(faces);
    for ( int dy = -2; dy <= 2; dy++ )
      for ( int dx = -2; dx <= 2; dx++ ) {
        const int f = faceAt[size_t(p.y() + dy)*size.width() + p.x() + dx];
        if ( f < 0 ) continue;
        DLFLFaceVertexPtrArray corners;
        faces[size_t(f)]->getCorners(corners);
        for ( DLFLFaceVertexPtr c : corners ) if ( c->vertex == v ) return true;
      }
    return false;
  }

  // Each change of the selection is in the next picture, also when the view turns at the
  // same time, and nothing of the old one stays
  void selectionChanges() {
    plain("colored");
    DLFLObject& o = window->mesh();
    QImage last = rhiPicture();
    const QImage without = last;
    const auto changed = [&](const char *what, bool turned = false) {
      if ( QTest::currentTestFailed() ) return;
      if ( turned ) { view->zoomIn(); rhiView->cameraMoved(); rhiView->mOnlyCameraMoved = false; }
      const QImage now = rhiPicture();
      QVERIFY2(now != last, what);
      last = now;
      drawsSame();
      QVERIFY2(!QTest::currentTestFailed(), what);
    };
    // Of the vertices that are seen, those nearest to the middle of the picture: it zooms in
    const auto seen = [&](int n) {
      const QImage now = rhiPicture();
      const std::vector<int> face = seenFaces(now.size()).inFront();
      const auto distance = [&](DLFLVertexPtr v) { const QPoint d = pixelOf(v->coords, now.size()) - now.rect().center(); return std::hypot(d.x(), d.y()); };
      std::vector<DLFLVertexPtr> all;
      for ( DLFLVertexPtr v : o.getVertexList() ) if ( isSeen(v, now.size(), face) ) all.push_back(v);
      std::sort(all.begin(), all.end(), [&](DLFLVertexPtr a, DLFLVertexPtr b) { return distance(a) < distance(b); });
      return n < int(all.size()) ? all[size_t(n)] : NULL;
    };
    const Vector3d move(0.2, 0.3, 0);
    const auto isVisible = [&](DLFLVertexPtr v) { const QSize size = rhiPicture().size(); return isSeen(v, size, seenFaces(size).inFront()); };
    // Those that are nearest to the eye, so that each is seen
    const Vector3d eye = view->mCamera->getEye();
    const auto nearest = [&eye](auto list, const auto& place, int n) {
      list.sort([&](const auto& a, const auto& b) { return norm(place(a) - eye) < norm(place(b) - eye); });
      return nth(list, n);
    };
    const auto edge = [&](int n) { return nearest(o.getEdgeList(), [](DLFLEdgePtr e) { return e->getMidPoint(); }, n); };
    const auto face = [&](int n) { return nearest(o.getFaceList(), [](DLFLFacePtr f) { return f->geomCentroid(); }, n); };
    const DLFLVertexPtr first = seen(0), other = seen(1);
    QVERIFY2(first && other, "two vertices must be visible in the picture");
    view->setSelectedVertex(first); changed("a vertex");
    view->setSelectedVertex(other); changed("another vertex");
    view->setSelectedEdge(edge(2)); changed("an edge", true);
    for ( int i : { 1, 4, 7 } ) { view->setSelectedFace(face(i)); changed("a face"); }
    view->setSelectedFaceVertex(face(9)->front()); changed("a corner", true);
    if ( QTest::currentTestFailed() ) return;
    // One that is visible now, and where it moves to: in a low view, the nearest one to the
    // eye was below the picture, and nothing that is seen changed
    DLFLVertexPtr moved = NULL;
    for ( int n = 0; !moved; n++ ) {
      const DLFLVertexPtr v = seen(n);
      QVERIFY2(v, "no vertex is visible before and after it moves");
      const Vector3d before = v->coords;
      v->coords += move;
      if ( isVisible(v) ) moved = v;
      v->coords = before;
    }
    view->setSelectedVertex(moved);
    last = rhiPicture();
    QVERIFY2(isVisible(moved), "the vertex must be visible before it moves");
    moved->coords += move;
    QVERIFY2(isVisible(moved), "the vertex must be visible where it has moved to");
    changed("a vertex that has moved");
    view->clearSelected(); changed("nothing");
    loaded.clear();
    plain("colored");
    // As before, but for the order of the edges, which a loaded model doesn't keep
    compare(without, rhiPicture());
  }

  // With several samples in each pixel, for a Mac whose OpenGL is Apple's software: the
  // steps in a line differ there, but not how dark the edges of a model are in all.
  // Measured there, at 100% and 150%: 0.04% to 0.78% apart.
  void edgesInTotal_data() {
    QTest::addColumn<QString>("model");
    for ( const QString& model : models ) QTest::newRow(qPrintable(model)) << model;
  }
  void edgesInTotal() {
    QFETCH(QString, model);
    plain(model);
    useRenderer(0);
    const QImage a = usualPicture(), b = rhiPicture();
    QCOMPARE(b.size(), a.size());
    double dark[2] = { 0, 0 };
    for ( int y = 0; y < a.height(); y++ )
      for ( int x = 0; x < a.width(); x++ ) { dark[0] += 255 - qGray(a.pixel(x, y)); dark[1] += 255 - qGray(b.pixel(x, y)); }
    QVERIFY(dark[0] > 255*100);
    const double apart = 100*std::abs(dark[1] - dark[0])/dark[0];
    qInfo("EDGES %d samples: with QRhi they are %.2f%% %s in all", surface().sampleCount(), apart, dark[1] < dark[0] ? "lighter" : "darker");
    if ( !softwareApple ) return; // draws() compares them there, with the samples of the program
    QCOMPARE(surface().sampleCount(), 4);
    if ( apart > 1 ) keep(a, b);
    QVERIFY2(apart <= 1, qPrintable(QString("%1% apart").arg(apart)));
  }

  // What the comparison on Apple's software OpenGL excuses: in real pictures, one of them
  // without a face, an edge or a vertex. If the usual one lacks it, that is found, and all
  // else is the same. If the one of QRhi lacks it, the pictures must still differ.
  void tellsWhatIsMissing_data() {
    QTest::addColumn<QString>("model");
    QTest::addColumn<int>("renderer");
    QTest::addColumn<QString>("extra");
    const auto row = [](const char *model, int renderer, const char *extra) {
      QTest::newRow(qPrintable(QString("%1, %2, %3").arg(model, rendererSlots[renderer][0], extra))) << model << renderer << extra;
    };
    for ( int r : { 1, 2, 3, 4, 6 } ) row("colored", r, "from nearby");
    for ( int r : { 3, 4 } ) row("repeated", r, "from nearby");
    for ( const char *extra : { "from nearby, without edges", "all points, from nearby", "selected, from nearby", "all points, from inside" } ) row("colored", 2, extra);
    row("repeated", 3, "all points, from nearby");
    // With faces behind it
    row("joined", 2, "from inside");
    row("joined", 3, "from inside");
    row("concave", 2, "from inside");
    // Smooth ones
    row("generated", 2, "from inside");
    row("generated", 2, "from nearby");
  }
  void tellsWhatIsMissing() {
    QFETCH(QString, model);
    QFETCH(int, renderer);
    QFETCH(QString, extra);
    useTexture(texture());
    plain(model);
    useRenderer(renderer);
    for ( const Extra& e : extras + once ) if ( extra == e.name ) e.show();
    DLFLObject& o = window->mesh();
    const PicturesOfBoth same = picturesOf([this]() { const QImage image = rhiPicture(); return std::pair(image, image); });
    const QImage& whole = same.rhi;
    DLFLFacePtrArray faces;
    o.getFaces(faces);
    std::map<int, int> sizes;
    for ( int f : seenFaces(whole.size()).inFront() ) if ( f >= 0 ) sizes[f]++;
    int tried = 0, edges = 0, points = 0, excusedFaces = 0, excusedEdges = 0;
    double least = 1e9;
    const auto both = [&](const auto& list, auto one, int& count, const char *what) {
      if ( !comparePictures(without(list, one), whole).tooMuch(boxOnApple) ) return; // what is behind it looks the same
      const PicturesOfBoth lacks = picturesOf([&]() { const QImage part = without(list, one); return std::pair(part, rhiPicture()); });
      count++;
      const Judged usual = judged(lacks.usual, lacks.rhi, lacks);
      // Not each of them: a line that meets others at a small angle, or a point on an edge,
      // could be a line that is too wide in the one of QRhi. And a software renderer can
      // draw an edge dashed on a face that is near, so without that face there is more of it.
      const bool sameMeans = !showsTexture() || compareFaces(lacks.usual, lacks.rhi, notInsideFaces(usual.left, whole.size())).worst <= faceTolerance;
      const bool excused = usual.left.holes + usual.left.lines > 0 && usual.fine(linesOnApple) && sameMeans;
      if ( excused && &count == &tried ) excusedFaces++;
      if ( excused && &count == &edges ) excusedEdges++;
      if ( !excused ) qInfo("%s missing in the usual picture isn't excused: %s", what, qPrintable(usual.text()));
      const PicturesOfBoth swapped = { lacks.rhi, lacks.usual, lacks.rhiFaces, lacks.usualFaces, lacks.rhiNumbers, lacks.usualNumbers };
      const Judged rhi = judged(swapped.usual, swapped.rhi, swapped);
      if ( rhi.fine(linesOnApple) ) keep(swapped.usual, swapped.rhi);
      QVERIFY2(!rhi.fine(linesOnApple), qPrintable(QString("%1 missing in the one of QRhi isn't found: %2").arg(what, rhi.text())));
      least = qMin(least, rhi.rest.worstBox);
      if ( &count != &tried ) return;
      // A face that is missing only once, and is there when both are drawn again
      const Judged once = judged(lacks.usual, whole, same);
      const bool onceMeans = !showsTexture() || compareFaces(lacks.usual, whole, notInsideFaces(once.left, whole.size())).worst <= faceTolerance;
      QVERIFY2(once.left.thisTime > 0 && once.fine(linesOnApple) && onceMeans, qPrintable(QString("a face missing once in the usual picture isn't excused: %1").arg(once.text())));
      for ( const PicturesOfBoth& again : { same, swapped } ) {
        const Judged onceRhi = judged(whole, lacks.usual, again);
        QVERIFY2(!onceRhi.fine(linesOnApple), qPrintable(QString("a face missing once in the one of QRhi isn't found: %1").arg(onceRhi.text())));
      }
    };
    for ( const auto& seen : sizes ) {
      const int f = seen.first;
      if ( seen.second < 1000 || tried == 3 ) continue;
      both(faces[size_t(f)]->material()->faces, faces[size_t(f)], tried, "a face"); // the drawings have them from there
      if ( QTest::currentTestFailed() ) return;
      // And the hole hides no edge that QRhi leaves out on that face
      if ( !GeometryRenderer::instance()->drawWireframe ) continue;
      DLFLFaceVertexPtrArray corners;
      faces[size_t(f)]->getCorners(corners);
      for ( DLFLFaceVertexPtr c : corners ) {
        const DLFLEdgePtr edge = c->getEdgePtr();
        if ( !comparePictures(without(o.getEdgeList(), edge), whole).tooMuch(boxOnApple) ) continue; // hidden, or out of the view
        const PicturesOfBoth lacks = picturesOf([&]() { return std::pair(without(faces[size_t(f)]->material()->faces, faces[size_t(f)]), without(o.getEdgeList(), edge)); });
        const Judged j = judged(lacks.usual, lacks.rhi, lacks);
        if ( j.fine(linesOnApple) ) keep(lacks.usual, lacks.rhi);
        QVERIFY2(!j.fine(linesOnApple), qPrintable(QString("an edge missing in QRhi's picture, where the usual one has a hole, isn't found: %1").arg(j.text())));
        break;
      }
    }
    if ( GeometryRenderer::instance()->drawWireframe )
      for ( DLFLEdgePtr e : std::vector<DLFLEdgePtr>(o.getEdgeList().begin(), o.getEdgeList().end()) ) {
        if ( edges == 3 ) break;
        both(o.getEdgeList(), e, edges, "an edge");
        if ( QTest::currentTestFailed() ) return;
      }
    if ( GeometryRenderer::instance()->drawVertices )
      for ( DLFLVertexPtr v : std::vector<DLFLVertexPtr>(o.getVertexList().begin(), o.getVertexList().end()) ) {
        if ( points == 2 ) break;
        both(o.getVertexList(), v, points, "a vertex");
        if ( QTest::currentTestFailed() ) return;
      }
    qInfo("MISSING %d faces, %d edges and %d vertices: %d of the faces and %d of the edges are excused in the usual picture, and none in the one of QRhi, where a box differs by %.1f at least", tried, edges, points, excusedFaces, excusedEdges, least);
    QVERIFY(excusedFaces > 0);
    if ( GeometryRenderer::instance()->drawWireframe ) QVERIFY(excusedEdges > 0);
    // Nothing is found in two pictures that are the same
    const Judged none = judged(same.usual, same.rhi, same);
    QCOMPARE(none.left.holes + none.left.lines, 0);
    plain(model);
  }

  // That a line on the patches that is missing is found with the limits of a software
  // renderer, and lines that are too thin or too faint: in real pictures, in which one line
  // after the other is replaced by what is behind it
  void tellsMissingLines_data() {
    QTest::addColumn<bool>("normals");
    QTest::newRow("a line of the grid") << false;
    QTest::newRow("a normal") << true;
  }
  void tellsMissingLines() {
    QFETCH(bool, normals);
    plain("colored");
    useRenderer(5);
    newPatches();
    GeometryRenderer::instance()->drawFaceNormals = normals;
    GeometryRenderer::instance()->drawWireframe = !normals;
    const QImage with = rhiPicture(), without = withoutLines([this]() { return rhiPicture(); });
    const double all = changeInAll(with, without);
    QVERIFY(all > 3*255*1000);
    const Vector3d eye = view->mCamera->getEye();
    std::vector<const TMPatch*> patches;
    for ( const TMPatchFace *face : view->patchObject->list() ) for ( const TMPatch& patch : face->patches() ) if ( patch.size() == 4 ) patches.push_back(&patch);
    const auto point = [](const TMPatch *patch, int i) { const GLdouble *p = patch->glPoints() + 3*i; return Vector3d(p[0], p[1], p[2]); };
    std::sort(patches.begin(), patches.end(), [&](const TMPatch *p, const TMPatch *q) { return norm(point(p, 5) - eye) < norm(point(q, 5) - eye); });
    const int longLine = 30, enough = normals ? 5 : 20;
    int tried = 0, shortOnes = 0, shortFound = 0;
    double leastBox = 1e9, leastTotal = 1e9;
    for ( const TMPatch *patch : patches ) {
      // Through the middle of the patch, or the normal at one of its points
      std::vector<Vector3d> line;
      if ( normals ) line = { point(patch, 5), point(patch, 5) + 0.25*patch->glNormal(1, 1) };
      else for ( int n = 0; n <= 6; n++ ) {
        const auto weight = [](double t, int i) { const double s = 1 - t; return i == 0 ? s*s*s : i == 1 ? 3*s*s*t : i == 2 ? 3*s*t*t : t*t*t; };
        Vector3d p(0, 0, 0);
        for ( int row = 0; row < 4; row++ ) for ( int i = 0; i < 4; i++ ) p += weight(n/6.0, i)*weight(0.5, row)*point(patch, 4*row + i);
        line.push_back(p);
      }
      QImage lacking = with;
      int gone = 0;
      for ( size_t n = 0; n + 1 < line.size(); n++ )
        for ( int step = 0; step <= 200; step++ ) {
          const QPoint p = pixelOf(line[n] + (step/200.0)*(line[n + 1] - line[n]), with.size());
          for ( const QPoint& q : { p, p + QPoint(1, 0), p - QPoint(1, 0), p + QPoint(0, 1), p - QPoint(0, 1) } ) {
            if ( !with.rect().contains(q) || lacking.pixel(q) == without.pixel(q) ) continue;
            lacking.setPixel(q, without.pixel(q));
            gone++;
          }
        }
      if ( gone < 12 ) continue; // hidden, or it comes straight at the eye
      const Difference d = comparePictures(with, lacking);
      const double apart = percentApart(all, changeInAll(lacking, without));
      if ( gone < longLine ) { // may be hidden in a crowd of others: only counted
        shortOnes++;
        shortFound += d.tooMuch(boxOfPatches) || apart > linesApart();
        continue;
      }
      tried++;
      leastBox = qMin(leastBox, d.worstBox);
      leastTotal = qMin(leastTotal, apart);
      if ( !d.tooMuch(boxOfPatches) && apart <= linesApart() ) keep(with, lacking);
      QVERIFY2(d.tooMuch(boxOfPatches) || apart > linesApart(), qPrintable(QString("a missing line of %1 pixels isn't found: %2; %3% of all lines").arg(gone).arg(d.text()).arg(apart)));
      if ( tried == enough ) break;
    }
    qInfo("LINES %d of them left out, one at a time, and each is found: a box differs by %.1f at least, and the total by %.3f%%", tried, leastBox, leastTotal);
    qInfo("LINES of fewer than %d pixels: %d of %d are found", longLine, shortFound, shortOnes);
    QCOMPARE(tried, enough);
    // All a bit fainter: no box finds that, only the total
    QImage faint = with;
    for ( int y = 0; y < with.height(); y++ )
      for ( int x = 0; x < with.width(); x++ ) {
        const QRgb p = with.pixel(x, y), q = without.pixel(x, y);
        const auto mix = [](int a, int b) { return qRound(a + 0.01*(b - a)); };
        faint.setPixel(x, y, qRgb(mix(qRed(p), qRed(q)), mix(qGreen(p), qGreen(q)), mix(qBlue(p), qBlue(q))));
      }
    const double fainter = percentApart(all, changeInAll(faint, without));
    qInfo("LINES 1%% fainter: %s; the total differs by %.2f%%", qPrintable(comparePictures(with, faint).text()), fainter);
    QVERIFY(!comparePictures(with, faint).tooMuch(boxOfPatches));
    QVERIFY2(fainter > linesApart(), qPrintable(QString::number(fainter)));
    // And too thin: real ones, half as wide as in the other picture
    double widths[2];
    int i = 0;
    for ( double least : { 2.0, 1.0 } ) {
      surface().drawing().setLineWidths(least, 0.125);
      const QImage lines = rhiPicture();
      widths[i++] = changeInAll(lines, withoutLines([this]() { return rhiPicture(); }));
    }
    surface().drawing().setLineWidths(leastWidth, widthSteps);
    qInfo("LINES half as wide: the total differs by %.1f%%", percentApart(widths[0], widths[1]));
    QVERIFY(percentApart(widths[0], widths[1]) > linesApart());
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
    // What isn't under it is the same, the model included: at the top, on the side of the
    // middle where the mouse is not, as the box is on the other one
    const int below = with.height()/10, quarter = with.width()/4;
    const int side = rhiView->mapFromGlobal(QCursor::pos()).x() < rhiView->width()/2 ? with.width() - quarter : 0;
    QCOMPARE(with.copy(side, 0, quarter, below), without.copy(side, 0, quarter, below));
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
    // But for the small axes, which are over that: smallAxes() looks at them
    QImage shown = with;
    shown.setDevicePixelRatio(1);
    const int size = int(70*rhiView->devicePixelRatioF());
    for ( QImage *image : { &painted, &shown } ) QPainter(image).fillRect(0, image->height() - size, size, size, Qt::white);
    compare(painted, shown);
    view->mShowSelectionWindow = view->mShowHUD = false;
  }

  // The choices of the Display menu, as it has them: all but the renderers and the full
  // screen, which is only another size
  QList<QAction*> displayChoices() {
    QList<QAction*> choices;
    for ( QMenuBar *bar : window->findChildren<QMenuBar*>() )
      for ( QAction *menu : bar->actions() ) {
        if ( !menu->menu() || menu->text().remove('&') != "Display" ) continue;
        for ( QAction *a : menu->menu()->actions() ) {
          if ( a->isSeparator() || a->text().contains("Full Screen") || a->text().remove('&') == "Renderer" ) continue;
          if ( a->menu() ) choices << a->menu()->actions();
          else choices << a;
        }
      }
    return choices;
  }
  // As drawsSame(), if QPainter draws something too: that is mirrored in no drawing. The
  // small axes are over it, and smallAxes() compares those.
  void drawsSamePainted() {
    const auto [a, b] = paintedPictures();
    if ( software && showsTexture() ) {
      const auto [usualSmaller, smaller] = withSameSizes([this]() { return paintedPictures(); });
      sameFaces(usualSmaller, smaller);
      if ( QTest::currentTestFailed() ) return;
      onlyFullSize(true);
      const auto [usualFull, full] = paintedPictures();
      compare(usualFull, full, true);
      onlyFullSize(false);
      return;
    }
    compare(a, b, true);
    if ( software && showsPatches() && !QTest::currentTestFailed() ) linesOfPatchesInTotal();
  }
  std::pair<QImage, QImage> paintedPictures() {
    const QImage b = rhiPicture();
    const std::initializer_list<bool GLWidget::*> flags = { &GLWidget::mShowHUD, &GLWidget::mShowFaceIDs, &GLWidget::mShowVertexIDs, &GLWidget::mShowEdgeIDs, &GLWidget::mShowSelectedIDs };
    QList<bool> shown;
    for ( auto flag : flags ) { shown << view->*flag; view->*flag = false; }
    QImage a = usualPictureAsRhi();
    int i = 0;
    for ( auto flag : flags ) view->*flag = shown[i++];
    QImage onTop(b.size(), QImage::Format_RGBA8888_Premultiplied), now = b;
    a.setDevicePixelRatio(1);
    now.setDevicePixelRatio(1);
    onTop.fill(Qt::transparent);
    QPainter painter(&onTop);
    painter.scale(double(b.width())/view->width(), double(b.height())/view->height());
    view->drawOverlays(&painter);
    painter.end();
    QPainter(&a).drawImage(0, 0, onTop);
    const int size = int(70*view->devicePixelRatioF());
    for ( QImage *image : { &a, &now } ) QPainter(image).fillRect(0, image->height() - size, size, size, Qt::white);
    return { a, now };
  }

  // Each renderer with each choice of the Display menu, one by one, and with all of them
  void displayMenu_data() {
    QTest::addColumn<QString>("model");
    QTest::addColumn<int>("renderer");
    // One model on GitHub's Mac, where the software OpenGL makes the tests slow. A Mac with
    // a graphics card, and every other system, compares all three.
    const QStringList all = { "colored", "cube", "joined" };
    for ( const QString& model : softwareApple ? all.mid(0, 1) : all )
      for ( int r = 0; r < 7; r++ ) QTest::newRow(qPrintable(QString("%1, %2").arg(model, rendererSlots[r][0]))) << model << r;
  }
  void displayMenu() {
    QFETCH(QString, model);
    QFETCH(int, renderer);
    useTexture(texture());
    const auto begin = [&]() {
      plain(model);
      useRenderer(renderer);
      if ( renderer == 5 ) newPatches();
      select(true, true, true, true); // for their numbers
    };
    const QList<QAction*> choices = displayChoices();
    QVERIFY2(choices.size() >= 16, qPrintable(QString::number(choices.size())));
    for ( const QAction *choice : choices ) {
      begin();
      const QImage usualBefore = usualPicture(), before = rhiPicture();
      const_cast<QAction*>(choice)->trigger();
      if ( renderer == 5 ) newPatches();
      const QImage after = rhiPicture();
      const QString name = choice->text().remove('&');
      // It changes something in both drawings or in none. A graphics card can calculate a few
      // pixels of the same scene in another way the next time.
      const int none = 20;
      const int usualChanges = changedPixels(usualBefore, usualPicture()), changes = changedPixels(before, after);
      qInfo("CHOICE %s changes %d pixels, and %d with QRhi", qPrintable(name), usualChanges, changes);
      // Antialiasing changes nothing in either if each pixel has several samples, and on
      // the patches up to 227 pixels were calculated in another way then
      if ( !name.contains("Antialiasing") ) QVERIFY2((changes > none) == (usualChanges > none), qPrintable(name));
      if ( renderer == 2 && !name.contains("Antialiasing") ) QVERIFY2(changes > none, qPrintable(name));
      drawsSamePainted();
      QVERIFY2(!QTest::currentTestFailed(), qPrintable(name));
    }
    // All that can be on together, as a sum
    begin();
    for ( QAction *choice : choices ) if ( choice->isCheckable() && !choice->text().contains("Wireframe") ) choice->trigger();
    if ( renderer == 5 ) newPatches();
    qInfo("CHOICE all of them");
    drawsSamePainted();
    plain(model);
  }

  // The letters and boxes of QPainter alone. In the usual drawing OpenGL draws them, and
  // with QRhi the computer, so their borders can be a bit different.
  void painted_data() {
    QTest::addColumn<int>("which");
    int i = 0;
    for ( const char *name : { "numbers of vertices", "numbers of edges", "numbers of faces", "numbers of what is selected", "the band" } ) QTest::newRow(name) << i++;
  }
  void painted() {
    QFETCH(int, which);
    plain("colored");
    view->setRenderingEnabled(false);
    if ( which == 3 ) select(true, true, true, false);
    const std::array<bool GLWidget::*, 5> flags = { &GLWidget::mShowVertexIDs, &GLWidget::mShowEdgeIDs, &GLWidget::mShowFaceIDs, &GLWidget::mShowSelectedIDs, &GLWidget::mShowHUD };
    view->*flags[size_t(which)] = true;
    const QImage a = usualPicture(), b = rhiPicture();
    const Difference d = comparePictures(a, b);
    qInfo("PAINTED %s: %s", QTest::currentDataTag(), qPrintable(d.text()));
    if ( d.tooMuch() ) keep(a, b);
    QVERIFY(otherColors(b) > 1000);
    view->*flags[size_t(which)] = false;
  }

  // Another size of the view, as in the full screen
  void sizes() {
    const QSize usual = view->size();
    for ( const QSize& size : { QSize(900, 520), QSize(420, 700), QSize(200, 160), usual } ) {
      view->setFixedSize(size);
      QCoreApplication::processEvents();
      QCOMPARE(view->size(), size);
      plain("colored");
      GeometryRenderer::instance()->drawVertices = true;
      drawsSame();
      if ( QTest::currentTestFailed() ) { view->setFixedSize(usual); return; }
    }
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

  // The cube of a program that starts as TopMod27 does, with the drawing that
  // TOPMOD_DRAWING says: its colors at some spots of each face, into a file. This is
  // the other half of startsAsTheProgram().
  void cubeColors() {
    const QString name = qEnvironmentVariable("TOPMOD_CUBE_COLORS");
    if ( name.isEmpty() ) QSKIP("only for startsAsTheProgram");
    QCOMPARE(GLWidget::sUsesRhi, drawingChoice() == "qrhi");
    QCOMPARE(view->context() == NULL, GLWidget::sUsesRhi);
    // Two windows may leave their views a different height, and the spots are compared
    view->setFixedSize(600, 300);
    QTRY_COMPARE(view->size(), QSize(600, 300));
    window->loadCube();
    QFile file(name + ".txt");
    QVERIFY(file.open(QIODevice::WriteOnly));
    int seen = 0;
    for ( const char *from : { "start", "behind" } ) {
      // Three faces are seen as the program starts, and the others from behind
      if ( QByteArray(from) == "behind" ) *view->mCamera = PerspCamera(Vector3d(-10, -10, -10), Vector3d(0, 0, 0), Vector3d(0, 1, 0));
      QImage image = view->grabFramebuffer();
      if ( image.format() == QImage::Format_ARGB32_Premultiplied ) image.reinterpretAsFormat(QImage::Format_RGB32);
      image = image.convertToFormat(QImage::Format_RGB32);
      QVERIFY(image.save(name + '-' + from + ".png"));
      double all[4][4], proj[4][4];
      view->mCamera->getMatrices(view->width(), view->height(), all, proj);
      const Vector3d eye = view->mCamera->getEye();
      int i = 0;
      for ( auto f = window->mesh().beginFace(); f != window->mesh().endFace(); ++f, ++i ) {
        const Vector3d middle = (*f)->geomCentroid(); // the cube is around 0, 0, 0
        if ( middle*(eye - middle) <= 0 ) continue;
        seen++;
        DLFLFaceVertexPtrArray corners;
        (*f)->getCorners(corners);
        std::vector<Vector3d> spots = { middle };
        for ( DLFLFaceVertexPtr c : corners ) spots.push_back(middle + 0.6*(c->vertex->coords - middle));
        for ( const Vector3d& p : spots ) {
          double e[4], s[4];
          for ( int k = 0; k < 4; k++ ) e[k] = all[k][0]*p[0] + all[k][1]*p[1] + all[k][2]*p[2] + all[k][3];
          for ( int k = 0; k < 4; k++ ) s[k] = proj[k][0]*e[0] + proj[k][1]*e[1] + proj[k][2]*e[2] + proj[k][3]*e[3];
          const int x = int((s[0]/s[3] + 1)/2*image.width()), y = int((1 - s[1]/s[3])/2*image.height());
          QVERIFY(image.rect().adjusted(2, 2, -2, -2).contains(x, y));
          // The middle one of 25 pixels: an edge behind the face may show through it there
          std::vector<int> around[3];
          for ( int dy = -2; dy <= 2; dy++ )
            for ( int dx = -2; dx <= 2; dx++ ) {
              const QRgb c = image.pixel(x + dx, y + dy);
              around[0].push_back(qRed(c)); around[1].push_back(qGreen(c)); around[2].push_back(qBlue(c));
            }
          for ( std::vector<int>& n : around ) std::sort(n.begin(), n.end());
          file.write(QString("face %1 at %2 %3: %4 %5 %6\n").arg(i).arg(x).arg(y).arg(around[0][12]).arg(around[1][12]).arg(around[2][12]).toLatin1());
        }
      }
    }
    QCOMPARE(seen, 6);
    if ( GLWidget::sUsesRhi ) {
      // A texture needs no OpenGL here, but where QRhi itself draws with it
      if ( surfaceOf(view).api() != QRhiWidget::Api::OpenGL ) QVERIFY(QOpenGLContext::currentContext() == NULL);
      useTexture(quarters(64));
      lookFrom(Vector3d(0, 0, 10));
      const QImage shown = [this]() { useRenderer(3); return view->grabFramebuffer().convertToFormat(QImage::Format_RGB32); }();
      if ( surfaceOf(view).api() != QRhiWidget::Api::OpenGL ) QVERIFY(QOpenGLContext::currentContext() == NULL);
      double front = 0;
      for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) front = std::max(front, (*v)->coords[2]);
      for ( double u : { 0.2, 0.8 } )
        for ( double v : { 0.2, 0.8 } )
          QVERIFY(sameShade(shown.pixel(pixelOf(Vector3d((2*u - 1)*front, (2*v - 1)*front, front), shown.size())), quarter(u, v)));
    }
    window->setModified(false);
  }
  // Everything above gives both views the same model, with one light and one camera.
  // This doesn't: it starts the program twice, once with each drawing, and loads the cube.
  void startsAsTheProgram() {
    QStringList lines[2];
    const char *const drawings[2] = { "new", "qrhi" };
    for ( int i = 0; i < 2; i++ ) {
      QProcess program;
      QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
      environment.insert("TOPMOD_DRAWING", drawings[i]);
      environment.insert("TOPMOD_CUBE_COLORS", dir.filePath(drawings[i]));
      program.setProcessEnvironment(environment);
      program.setProcessChannelMode(QProcess::MergedChannels);
      program.start(QCoreApplication::applicationFilePath(), { "cubeColors" });
      QVERIFY2(program.waitForFinished(300000), qPrintable(program.errorString()));
      const QByteArray said = program.readAll();
      QVERIFY2(program.exitStatus() == QProcess::NormalExit && program.exitCode() == 0, said.constData());
      QFile file(dir.filePath(QString(drawings[i]) + ".txt"));
      QVERIFY2(file.open(QIODevice::ReadOnly), said.constData());
      lines[i] = QString::fromLatin1(file.readAll()).split('\n', Qt::SkipEmptyParts);
      QCOMPARE(int(lines[i].size()), 6*5);
    }
    double worst = 0;
    QString where;
    for ( int n = 0; n < lines[0].size(); n++ ) {
      const QStringList a = lines[0][n].split(": "), b = lines[1][n].split(": ");
      QCOMPARE(b[0], a[0]); // the same spot of the same face
      const QStringList p = a[1].split(' '), q = b[1].split(' ');
      if ( n % 5 == 0 ) qInfo("CUBE %s: %s in the normal drawing, %s with --qrhi", qPrintable(a[0]), qPrintable(a[1]), qPrintable(b[1]));
      for ( int c = 0; c < 3; c++ ) {
        const double d = std::abs(p[c].toDouble() - q[c].toDouble());
        if ( d > worst ) { worst = d; where = lines[0][n] + " in the normal drawing, " + b[1] + " with --qrhi"; }
      }
    }
    if ( worst > boxTolerance )
      for ( const char *from : { "start", "behind" } ) {
        const QImage a(dir.filePath(QString("new-%1.png").arg(from))), b(dir.filePath(QString("qrhi-%1.png").arg(from)));
        if ( !pictures.isEmpty() ) besides(a, b).save(QDir(pictures).filePath(QString("qrhi-starts-%1-%2.png").arg(from).arg(view->devicePixelRatioF()*100)));
      }
    QVERIFY2(worst <= boxTolerance, qPrintable(QString("a color differs by %1: %2").arg(worst).arg(where)));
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
    const Memory before = memoryOfProgram();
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
    const Memory after = memoryOfProgram();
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
    qInfo("TIME memory with 200000 faces, %s: %.0f MB before its first picture, %.0f MB after it, %.0f MB at most; %.0f MB when it has turned",
      drawingChoice().constData(), before.now, after.now, after.most, memoryOfProgram().now);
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
