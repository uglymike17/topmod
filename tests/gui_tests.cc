// Drives the program like a user would: menu actions, mouse clicks and files.
// It needs a screen; on a Linux server, run it with xvfb-run.

#include <QtTest>
#include <QtWidgets>
#include <QSurfaceFormat>

#include <cmath>
#include <functional>
#include <set>

#include "Camera3.hh"
#include "MainWindow.hh"
#include "TopMod.hh"
#include "DLFLPicture.hh"
#include "DLFLBuild.hh"
#include "drawing_choice.hh"
#include "failing_new.hh"
#include "mesh_check.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

// Reaches the mesh, which MainWindow keeps to itself
class Window : public MainWindow {
  // The tests change the values of the tools
  friend class GuiTests;
public:
  DLFLObject& mesh() { return object; }
  size_t undoSteps() { return undoList.size(); }
  size_t redoSteps() { return redoList.size(); }
};

class GuiTests : public QObject {
  Q_OBJECT

  Window *window;
  GLWidget *view;
  QTemporaryDir dir;

  // Counted by saving, because that is also how a user gets at the result
  struct Counts { int vertices, faces; };
  Counts counts() {
    const QString name = dir.filePath("counts.obj");
    if ( !window->saveFile(name) ) return { -1, -1 };
    return countsIn(name);
  }
  static Counts countsIn(const QString& name) {
    QFile file(name);
    if ( !file.open(QIODevice::ReadOnly) ) return { -1, -1 };
    Counts c = { 0, 0 };
    for ( const QByteArray& line : file.readAll().split('\n') ) {
      if ( line.startsWith("v ") ) c.vertices++;
      if ( line.startsWith("f ") ) c.faces++;
    }
    return c;
  }

  QStatusBar *statusBar() { return static_cast<QMainWindow*>(window)->statusBar(); }

  // A model of the program under another name in the test folder
  QString copyModel(const QString& model, const QString& name) {
    const QString to = dir.filePath(name);
    QFile::remove(to);
    return QFile::copy(QString(TOPMOD_MODELS) + "/" + model, to) ? to : QString();
  }
  static QByteArray contents(const QString& name) {
    QFile file(name);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
  }
  int faces() { return int(window->mesh().num_faces()); }
  // The model as an undo step keeps it, materials included
  std::string model() {
    StringStream mesh, materials;
    window->mesh().writeDLFL(mesh, materials);
    return mesh.str() + materials.str();
  }

  // Answers each message box that comes up with the button, as long as it
  // lives, and keeps what the boxes said
  struct Answer {
    QTimer timer;
    QStringList told;
    explicit Answer(QMessageBox::StandardButton button) {
      QObject::connect(&timer, &QTimer::timeout, [this, button]() {
        if ( QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()) ) {
          told << box->text();
          if ( QAbstractButton *b = box->button(button) ) b->click();
          else box->close();
        }
      });
      timer.start(50);
    }
  };

  // The thicknesses of the crust, the two wireframes and the columns, and the width of
  // the second wireframe
  QList<QDoubleSpinBox*> thicknessBoxes() {
    const HighgenusMode *mode = window->mHighgenusMode;
    QList<QDoubleSpinBox*> boxes = mode->mRindModelingThicknessWidget->findChildren<QDoubleSpinBox*>();
    boxes += mode->mWireframeModelingWidget->findChildren<QDoubleSpinBox*>();
    boxes += mode->mWireframeModeling2Widget->findChildren<QDoubleSpinBox*>();
    boxes += mode->mColumnModelingWidget->findChildren<QDoubleSpinBox*>().mid(0, 1); // without the segments
    return boxes;
  }
  // Gives them back the values they had, when it goes
  struct Thicknesses {
    const QList<QDoubleSpinBox*> boxes;
    QList<double> before;
    explicit Thicknesses(const QList<QDoubleSpinBox*>& b) : boxes(b) { for ( QDoubleSpinBox *box : boxes ) before << box->value(); }
    ~Thicknesses() {
      for ( int i = 0; i < boxes.size(); i++ ) {
        boxes[i]->setRange(-1e9, 1e9);
        boxes[i]->setValue(before[i]);
      }
    }
  };

  // The center of the cube, or of what was made from it, is in the middle
  QPoint middle() { return view->rect().center(); }

  void click(QPoint p) {
    QTest::mouseClick(view, Qt::LeftButton, Qt::NoModifier, p);
    QCoreApplication::processEvents();
  }

  // The tools ask the keyboard for Shift, not the mouse event
  void shiftClick(QPoint p) {
    QTest::keyPress(view, Qt::Key_Shift, Qt::ShiftModifier);
    QTest::mouseClick(view, Qt::LeftButton, Qt::ShiftModifier, p);
    QTest::keyRelease(view, Qt::Key_Shift);
    QCoreApplication::processEvents();
  }

  // On a face that can be seen, close to one of its corners, so that a click
  // there picks the corner whatever the size of the view
  QPoint nearACorner() {
    view->grabFramebuffer(); // the view is read as it was last drawn
    GLdouble model[16], proj[16], x, y, z; GLint area[4];
    view->getView(model, proj, area);
    for ( auto f = window->mesh().beginFace(); f != window->mesh().endFace(); ++f ) {
      const Vector3d c = (*f)->geomCentroid();
      gluProject(c[0], c[1], c[2], model, proj, area, &x, &y, &z);
      if ( view->selectFace(qRound(x), qRound(y)) != *f ) continue; // turned away
      const Vector3d p = c + 0.8*((*f)->front()->getVertexCoords() - c);
      gluProject(p[0], p[1], p[2], model, proj, area, &x, &y, &z);
      return QPoint(qRound(x), view->height() - qRound(y));
    }
    return middle();
  }

  // The text of an action as a user sees it: a single & marks its key, and &&
  // stands for &
  static QString shown(const QAction *a) { return a->text().replace("&&", "\n").remove('&').replace('\n', '&'); }

  // An action of the window, by the text a user sees
  QAction *action(const QString& text) {
    for ( QAction *a : window->findChildren<QAction*>(Qt::FindDirectChildrenOnly) )
      if ( shown(a) == text ) return a;
    return nullptr;
  }

  // Each way of drawing: the keys 1 to 7
  bool drawsEachWay() {
    bool ok = true;
    for ( int key = Qt::Key_1; key <= Qt::Key_7; key++ ) {
      for ( QAction *action : window->findChildren<QAction*>() )
        if ( action->shortcut() == QKeySequence(key) ) action->trigger();
      if ( view->grabFramebuffer().isNull() ) ok = false;
    }
    return ok;
  }

  // The points of the curved patches, as the view has them and as they are for the model now
  std::vector<double> pointsOf(TMPatchObjectPtr patches) {
    std::vector<double> points;
    for ( const TMPatchFace *face : patches->list() )
      for ( const TMPatch& patch : face->patches() ) points.insert(points.end(), patch.glPoints(), patch.glPoints() + 3*patch.size()*patch.size());
    return points;
  }
  std::vector<double> pointsNow() {
    TMPatchObject patches(0);
    patches.makeIfOld(&window->mesh());
    return pointsOf(&patches);
  }
  void noPatches(const char *when) {
    QVERIFY2(view->patchobject() && view->patchobject()->isOld() && view->patchobject()->list().empty(), when);
  }
  // The patches alone, without edges, as large as the view
  struct PatchView {
    Window *window;
    GLWidget *view;
    explicit PatchView(Window *w) : window(w), view(w->getActive()) { window->usePatchRenderer(); view->toggleWireframe(); }
    ~PatchView() { view->toggleWireframe(); window->useLightedRenderer(); view->setLightIntensity(GLWidget::startLightIntensity); }
    void fill() {
      std::vector<Vector3d> points;
      for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) points.push_back((*v)->coords);
      view->frame(points);
    }
  };
  // How much the pictures differ in a color at most. Some drivers draw the same numbers a
  // step brighter or darker the second time.
  static int difference(const QImage& a, const QImage& b) {
    if ( a.size() != b.size() ) return 255;
    int most = 0;
    for ( int y = 0; y < a.height(); y++ ) for ( int x = 0; x < a.width(); x++ ) {
      const QRgb p = a.pixel(x, y), q = b.pixel(x, y);
      most = std::max({ most, std::abs(qRed(p) - qRed(q)), std::abs(qGreen(p) - qGreen(q)), std::abs(qBlue(p) - qBlue(q)) });
    }
    return most;
  }
  static bool same(const QImage& a, const QImage& b) { return difference(a, b) <= 2; }

  // The patches are those of the model as it is now. They have their light too: the picture
  // is the same as with patches that are made again.
  void showsThePatches(const char *when) {
    QCoreApplication::processEvents();
    const QImage picture = view->grabFramebuffer();
    QVERIFY2(!view->patchobject()->isOld(), when);
    QVERIFY2(int(view->patchobject()->list().size()) == faces(), when);
    QVERIFY2(pointsOf(view->patchobject()) == pointsNow(), when);
    view->recomputePatches();
    view->recomputeNormals();
    view->redraw();
    QVERIFY2(same(view->grabFramebuffer(), picture), when);
    window->useNormalRenderer();
    const bool differs = difference(view->grabFramebuffer(), picture) > 20;
    window->usePatchRenderer();
    QVERIFY2(differs, when);
    QVERIFY2(same(view->grabFramebuffer(), picture), when);
  }

  QList<QUrl> opened; // by the Help menu, instead of in a browser

  // A cube of 8 points and 6 faces in a file of another program. The STL file
  // has two triangles for each face.
  QString writeCube(const QString& name) {
    static const int points[8][3] = { {0,0,0}, {1,0,0}, {0,1,0}, {1,1,0}, {0,0,1}, {1,0,1}, {0,1,1}, {1,1,1} };
    static const int sides[6][4] = { {0,2,3,1}, {4,5,7,6}, {0,1,5,4}, {2,6,7,3}, {0,4,6,2}, {1,3,7,5} };
    return writeModel(name, points, 8, sides, 6);
  }
  QString writeModel(const QString& name, const int (*points)[3], int numPoints, const int (*sides)[4], int numSides) {
    QByteArray text;
    const auto point = [&](int p) { return QByteArray::number(points[p][0]) + ' ' + QByteArray::number(points[p][1]) + ' ' + QByteArray::number(points[p][2]); };
    if ( name.endsWith("stl", Qt::CaseInsensitive) ) {
      text = "solid test\n";
      for ( int s = 0; s < numSides; s++ )
        for ( int half = 0; half < 2; half++ ) {
          text += "facet normal 0 0 0\nouter loop\n";
          for ( int corner : { 0, half + 1, half + 2 } ) text += "vertex " + point(sides[s][corner]) + '\n';
          text += "endloop\nendfacet\n";
        }
      text += "endsolid test\n";
    } else {
      const QByteArray p = QByteArray::number(numPoints), f = QByteArray::number(numSides);
      text = name.endsWith("ply", Qt::CaseInsensitive)
        ? "ply\nformat ascii 1.0\nelement vertex " + p + "\nproperty float x\nproperty float y\nproperty float z\nelement face " + f
          + "\nproperty list uchar int vertex_indices\nend_header\n"
        : "OFF\n" + p + ' ' + f + " 0\n";
      for ( int i = 0; i < numPoints; i++ ) text += point(i) + '\n';
      for ( int s = 0; s < numSides; s++ ) {
        text += '4';
        for ( int corner : { 0, 1, 2, 3 } ) text += ' ' + QByteArray::number(sides[s][corner]);
        text += '\n';
      }
    }
    return writeText(name, text);
  }
  QString writeText(const QString& name, const QByteArray& text) {
    const QString to = dir.filePath(name);
    QFile file(to);
    if ( !file.open(QIODevice::WriteOnly) || file.write(text) != text.size() ) return QString();
    return to;
  }

  // A picture of one color, in the format of its name or in this one
  QString writePicture(const QString& name, QColor color, const char *format = nullptr) {
    QImage image(20, 10, QImage::Format_RGB32);
    image.fill(color);
    const QString to = dir.filePath(name);
    return image.save(to, format) ? to : QString();
  }
  // The color in the middle of a face of the cube, as the textured renderer draws it
  QColor textured() {
    window->useTexturedRenderer();
    const QImage image = view->grabFramebuffer().convertToFormat(QImage::Format_RGB32);
    return image.pixelColor(image.width()/2 + 8, image.height()/2 + 8);
  }
  static bool sameColor(QColor a, QColor b) {
    return qMax(qAbs(a.red() - b.red()), qMax(qAbs(a.green() - b.green()), qAbs(a.blue() - b.blue()))) <= 6;
  }
  int texturesInOpenGL() {
    view->makeCurrent();
    int n = 0;
    for ( GLuint name = 1; name < 5000; name++ ) n += glIsTexture(name) == GL_TRUE;
    return n;
  }

private slots:
  void openedUrl(const QUrl& url) { opened << url; }

  void initTestCase() {
    QStandardPaths::setTestModeEnabled(true);
    QVERIFY(dir.isValid());
    // A connection Qt rejects or warns about (shown by Qt's debug libraries)
    QTest::failOnWarning(QRegularExpression("QObject::connect"));
    window = new Window();
    view = window->getActive();
    window->resize(1000, 800);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QVERIFY(view->isValid());
    window->mToolOptionsDockWidget->hide(); // may lie on top of the view
    qInfo("scale factor %g, view of %d by %d", view->devicePixelRatioF(), view->width(), view->height());
  }

  // The start of the program on a screen of each size: the free area, without
  // the task bar. The scaled ones are as Qt counts them, 1920 x 1080 at 150%.
  void startPlaces_data() {
    QTest::addColumn<QRect>("available");
    QTest::addColumn<QSize>("size"); // of the window without its frame
    QTest::newRow("large, 2560 x 1440") << QRect(0, 0, 2560, 1392) << QSize(1400, 1120);
    QTest::newRow("large, second screen") << QRect(-3840, 200, 3840, 2100) << QSize(1400, 1120);
    QTest::newRow("1920 x 1080") << QRect(0, 0, 1920, 1032) << QSize(1400, 1001);
    QTest::newRow("small, 1920 x 1080 at 150%") << QRect(0, 0, 1280, 672) << QSize(1280, 641);
    QTest::newRow("small, 1366 x 768 at 150%") << QRect(0, 0, 911, 464) << QSize(911, 433);
    QTest::newRow("small, MacBook 1440 x 900") << QRect(0, 33, 1440, 797) << QSize(1400, 766);
    QTest::newRow("small, 1024 x 768") << QRect(0, 0, 1024, 720) << QSize(1024, 689);
  }
  void startPlaces() {
    QFETCH(QRect, available);
    QFETCH(QSize, size);
    const QMargins frame(0, 31, 0, 0);
    // The script editor where nothing was saved, where it fits, over the
    // model, and on a screen that is gone
    for ( const QRect& scripts : { QRect(20, available.bottom() - 500, 500, 300), QRect(available.topRight() - QPoint(300, -10), QSize(290, 120)),
                                   QRect(available.center() - QPoint(250, 150), QSize(500, 300)), QRect(9000, 9000, 500, 300) } ) {
      const MainWindow::Places p = MainWindow::startPlaces(available, frame, QRect(0, 0, 200, 300), scripts);
      QCOMPARE(p.window.marginsRemoved(frame).size(), size);
      QVERIFY(available.contains(p.window));
      QVERIFY((p.window.center() - available.center()).manhattanLength() <= 2);
      const int half = qMin(80, p.window.height()/7);
      const QRect model(p.window.center() - QPoint(half, half), QSize(2*half, 2*half));
      for ( const QRect& r : { p.toolOptions, p.scriptEditor } ) {
        QVERIFY(available.contains(r));
        QVERIFY(!r.intersects(model));
      }
      QVERIFY(!p.toolOptions.intersects(p.scriptEditor));
      QCOMPARE(p.toolOptions.size(), QSize(200, 300));
      QVERIFY(p.scriptEditor.width() >= 290 && p.scriptEditor.height() >= 120);
    }
  }

  // The same on this screen, and as on smaller ones. Not with a second window: there is only ever one,
  // and the windows of its tools outlive it.
  void startsOnThisScreen_data() {
    QTest::addColumn<QRect>("available");
    const QRect screen = window->screen()->availableGeometry();
    QTest::newRow("this screen") << screen;
    for ( const QSize& size : { QSize(1024, 720), QSize(911, 464), QSize(683, 480) } )
      if ( screen.contains(QRect(screen.topLeft(), size)) )
        QTest::addRow("%d x %d", size.width(), size.height()) << QRect(screen.topLeft(), size);
  }
  void startsOnThisScreen() {
    QFETCH(QRect, available);
    Window& start = *window;
    const QRect before = start.geometry();
    QList<QDockWidget*> docks = { start.mToolOptionsDockWidget };
#ifdef WITH_PYTHON
    docks << start.mScriptEditorDockWidget;
#endif
    QList<QRect> places;
    QList<bool> shown;
    for ( const QDockWidget *dock : docks ) { places << dock->geometry(); shown << dock->isVisible(); }
    const auto restore = qScopeGuard([&]() {
      for ( int i = 0; i < docks.size(); i++ ) { docks[i]->setGeometry(places[i]); docks[i]->setVisible(shown[i]); }
      start.setGeometry(before);
      QCoreApplication::processEvents();
    });
    start.hide();
    for ( QDockWidget *dock : docks ) dock->hide();
    start.mStartPlaces = MainWindow::Places();
    start.placeAtStart(available);
    start.show();
    QVERIFY(QTest::qWaitForWindowExposed(&start));
    start.placeAtStart(available);
    for ( QDockWidget *dock : docks ) dock->show();
    QCoreApplication::processEvents();
    const auto text = [&](const QRect& r) {
      QString all;
      for ( const QRect& one : { r, available } )
        all += QString("%1 x %2 at %3, %4; ").arg(one.width()).arg(one.height()).arg(one.x()).arg(one.y());
      return all.toUtf8();
    };
    // macOS only has whole scales. At 150%, which is only for this test, 683
    // points are half a pixel wider than a screen of 1024: a place can be a point
    // off, and macOS makes a window that is too wide a bit smaller than the screen.
    int slack = 0, smallerBy = 0;
#ifdef Q_OS_MACOS
    if ( start.devicePixelRatioF() != int(start.devicePixelRatioF()) ) { slack = 1; smallerBy = 40; }
#endif
    const QRect room = available.adjusted(-slack, -slack, slack, slack);
    QTRY_VERIFY2(room.contains(start.frameGeometry()), text(start.frameGeometry()));
    QVERIFY2((start.frameGeometry().center() - available.center()).manhattanLength() <= 4, text(start.frameGeometry()));
    const QSize expected = QSize(1400, 1120).boundedTo(available.size().shrunkBy(start.windowHandle()->frameMargins()));
    const QSize missing = expected - start.size();
    QVERIFY2(qMin(missing.width(), missing.height()) >= -slack && qMax(missing.width(), missing.height()) <= smallerBy, text(start.geometry()));
    const GLWidget *model = start.getActive();
    const QPoint middle = model->mapToGlobal(model->rect().center());
    for ( const QWidget *dock : docks ) {
      QVERIFY2(room.contains(dock->frameGeometry()), text(dock->frameGeometry()));
      QVERIFY2(!dock->frameGeometry().contains(middle), text(dock->frameGeometry()));
    }
    // Called again, it leaves a window that was moved alone
    start.resize(start.size() - QSize(40, 20));
    start.move(available.topLeft());
    QCoreApplication::processEvents();
    const QSize smaller = start.size();
    start.placeAtStart(available);
    QCOMPARE(start.size(), smaller);
  }

  void init() {
    window->setModified(false);
    view->resetCamera();
    window->loadCube();
    // The model before the cube is an undo step: the tests count from none
    window->clearUndoList();
    view->clearSelected();
  }

  void cleanupTestCase() {
    window->setModified(false);
    delete window;
    QCOMPARE(TexturedRenderer::texture.id(), 0u); // freed with the view
  }

  void drawsTheCube() {
    QImage image = view->grabFramebuffer().convertToFormat(QImage::Format_RGB32);
    const QColor background = image.pixelColor(image.width() - 5, 5);
    const QColor cube = image.pixelColor(image.width()/2 + 8, image.height()/2 + 8);
    QVERIFY2(cube != background, qPrintable("both are " + cube.name()));
    QVERIFY(cube.red() > cube.blue()); // it is orange
  }

  // The three faces that can be seen are three different ones, and a click next
  // to the cube selects nothing. This fails if scaled displays go wrong.
  void picksWhatIsUnderTheMouse() {
    window->setMode(MainWindow::SelectFace);
    QSet<DLFLFacePtr> found;
    for ( QPoint offset : { QPoint(0, -25), QPoint(-20, 15), QPoint(20, 15) } ) {
      DLFLFacePtr face = view->selectFace(middle().x() + offset.x(), view->height() - middle().y() - offset.y());
      QVERIFY(face != NULL);
      found.insert(face);
    }
    QCOMPARE(int(found.size()), 3);
    QVERIFY(view->selectFace(10, 10) == NULL);

    click(middle() + QPoint(0, -25));
    QCOMPARE(view->numSelectedFaces(), 1);
  }

  // A corner is picked by where it is on the screen. On a face as small as the
  // pick area all corners are inside it, and picking took the nearest in depth.
  void picksTheCornerUnderTheMouse() {
    window->setMode(MainWindow::SelectCorner);
    GLdouble model[16], proj[16]; GLint area[4];
    // Where a point is on the screen, with y upwards as the picking takes it
    auto screen = [&](const Vector3d& p) {
      GLdouble x, y, z;
      gluProject(p[0], p[1], p[2], model, proj, area, &x, &y, &z);
      return QPoint(qRound(x), qRound(y));
    };
    // Away from the cube, until it is about as large as the pick area
    for ( int i = 0; i < 100; i++ ) {
      view->getView(model, proj, area);
      QRect box;
      for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v )
        box |= QRect(screen((*v)->getCoords()), QSize(1, 1));
      if ( box.width() < 22 && box.height() < 22 ) break;
      view->zoomOut();
    }
    int faces = 0, corners = 0;
    for ( auto f = window->mesh().beginFace(); f != window->mesh().endFace(); ++f ) {
      const QPoint centre = screen((*f)->geomCentroid());
      if ( view->selectFace(centre.x(), centre.y()) != *f ) continue; // turned away
      faces++;
      DLFLFaceVertexPtr head = (*f)->front(), corner = head;
      do {
        // Inside the face, close to the corner
        const QPoint spot = screen((*f)->geomCentroid() + 0.7*(corner->getVertexCoords() - (*f)->geomCentroid()));
        // The pick area holds every corner of the face, so that only the
        // distance on the screen can tell them apart
        DLFLFaceVertexPtr other = head;
        do {
          const QPoint d = screen(other->getVertexCoords()) - spot;
          QVERIFY2(qAbs(d.x()) < 18 && qAbs(d.y()) < 18, "the face is too large for this test");
          other = other->next();
        } while ( other != head );
        QCOMPARE(view->selectFaceVertex(*f, spot.x(), spot.y()), corner);
        corners++;
        corner = corner->next();
      } while ( corner != head );
    }
    QCOMPARE(faces, 3);
    QCOMPARE(corners, 12);
    window->setMode(MainWindow::NormalMode);
  }

  // Delete Selected deletes edges and vertices. A face can't be deleted on its
  // own, and the status bar says so instead of doing nothing.
  void saysAFaceCantBeDeleted() {
    window->setMode(MainWindow::SelectFace);
    click(middle() + QPoint(0, -25));
    QCOMPARE(view->numSelectedFaces(), size_t(1));
    statusBar()->clearMessage();
    window->deleteSelected();
    // Before counting: saving to count says "File saved"
    QVERIFY2(statusBar()->currentMessage().contains("face"), qPrintable(statusBar()->currentMessage()));
    QCOMPARE(counts().faces, 6);
    window->setMode(MainWindow::NormalMode);
  }

  // With nothing selected, Delete Selected and Collapse Selected Edges do
  // nothing: no undo step, and the model isn't marked as modified. They read
  // the first element of the empty list.
  void nothingSelectedDoesNothing_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("mode");
    for ( const char *name : { "Delete Selected", "Collapse Selected Edges" } ) {
      QTest::newRow(qPrintable(QString(name) + ", edge mode")) << QString(name) << int(MainWindow::SelectEdge);
      QTest::newRow(qPrintable(QString(name) + ", vertex mode")) << QString(name) << int(MainWindow::SelectVertex);
    }
  }

  void nothingSelectedDoesNothing() {
    QFETCH(QString, name);
    QFETCH(int, mode);
    QAction *act = action(name);
    QVERIFY(act);
    window->setMode(MainWindow::Mode(mode));
    // Selected once, then no longer: the lists are empty, and keep their memory
    view->setSelectedVertex(*window->mesh().beginVertex());
    view->setSelectedEdge(*window->mesh().beginEdge());
    view->clearSelected();
    QCOMPARE(window->undoSteps(), size_t(0));
    QVERIFY(!window->isModified());
    act->trigger();
    QCOMPARE(window->undoSteps(), size_t(0));
    QVERIFY(!window->isModified());
    QCOMPARE(counts().faces, 6);
    QCOMPARE(counts().vertices, 8);
    window->setMode(MainWindow::NormalMode);
  }

  // Delete Selected with several vertices or edges. With vertices it went on
  // with vertices and edges that an earlier deletion had freed.
  void deletesWhatIsSelected_data() {
    QTest::addColumn<int>("mode");
    QTest::addColumn<int>("count");
    for ( int n : { 1, 2, 3, 8 } )
      QTest::newRow(qPrintable(QString("%1 vertices").arg(n))) << int(MainWindow::SelectVertex) << n;
    for ( int n = 1; n <= 12; n++ )
      QTest::newRow(qPrintable(QString("%1 edges").arg(n))) << int(MainWindow::SelectEdge) << n;
  }

  void deletesWhatIsSelected() {
    QFETCH(int, mode);
    QFETCH(int, count);
    const bool vertices = mode == MainWindow::SelectVertex;
    window->setMode(MainWindow::Mode(mode));
    DLFLObject& mesh = window->mesh();
    // The first ones of the mesh, and the edges that go with them
    QSet<DLFLVertexPtr> selectedVertices;
    QSet<DLFLEdgePtr> goes;
    if ( vertices ) {
      for ( auto v = mesh.beginVertex(); int(selectedVertices.size()) < count; ++v ) {
        view->setSelectedVertex(*v);
        selectedVertices.insert(*v);
      }
      for ( auto e = mesh.beginEdge(); e != mesh.endEdge(); ++e ) {
        DLFLVertexPtr a, b;
        (*e)->getVertexPointers(a, b);
        if ( selectedVertices.contains(a) || selectedVertices.contains(b) ) goes.insert(*e);
      }
    } else {
      for ( auto e = mesh.beginEdge(); int(goes.size()) < count; ++e ) {
        view->setSelectedEdge(*e);
        goes.insert(*e);
      }
    }
    QCOMPARE(int(vertices ? view->numSelectedVertices() : view->numSelectedEdges()), count);
    QVector<uint> goneIds;
    for ( DLFLVertexPtr v : selectedVertices ) goneIds << v->getID();

    QAction *remove = action("Delete Selected");
    QVERIFY(remove);
    remove->trigger();

    QCOMPARE(int(view->numSelectedVertices() + view->numSelectedEdges()), 0);
    QCOMPARE(int(mesh.num_edges()), 12 - int(goes.size()));
    for ( auto v = mesh.beginVertex(); v != mesh.endVertex(); ++v )
      QVERIFY2(!goneIds.contains((*v)->getID()), "a selected vertex is still there");
    const std::vector<std::string> problems = meshcheck::problems(mesh);
    QVERIFY2(problems.empty(), problems.empty() ? "" : problems.front().c_str());
    QVERIFY(drawsEachWay());
    QCOMPARE(window->undoSteps(), size_t(1));
    QVERIFY(window->isModified());
    window->undo();
    QCOMPARE(int(mesh.num_edges()), 12);
    window->setMode(MainWindow::NormalMode);
  }

  // Collapse Selected Edges with several edges. It worked out the normals
  // after each collapse, while the patches still pointed to the faces that
  // the collapse had freed. And a collapse that leaves a face of two sides
  // deletes one of them too, which may be a selected edge still to come.
  void collapsesWhatIsSelected_data() {
    QTest::addColumn<int>("count");
    for ( int n : { 2, 3, 4, 8, 12 } ) QTest::newRow(qPrintable(QString("%1 edges").arg(n))) << n;
  }

  void collapsesWhatIsSelected() {
    QFETCH(int, count);
    window->setMode(MainWindow::SelectEdge);
    DLFLObject& mesh = window->mesh();
    // Face by face, so that the edges of one face come one after the other
    QVector<uint> ids;
    for ( auto f = mesh.beginFace(); f != mesh.endFace() && ids.size() < count; ++f ) {
      DLFLEdgePtrArray edges;
      (*f)->getEdges(edges);
      for ( DLFLEdgePtr e : edges )
        if ( ids.size() < count && !ids.contains(e->getID()) ) { view->setSelectedEdge(e); ids << e->getID(); }
    }
    QCOMPARE(int(view->numSelectedEdges()), count);

    QAction *collapse = action("Collapse Selected Edges");
    QVERIFY(collapse);
    collapse->trigger();

    QCOMPARE(int(view->numSelectedEdges()), 0);
    for ( auto e = mesh.beginEdge(); e != mesh.endEdge(); ++e )
      QVERIFY2(!ids.contains((*e)->getID()), "a selected edge is still there");
    QVERIFY(int(mesh.num_edges()) <= 12 - count);
    const std::vector<std::string> problems = meshcheck::problems(mesh);
    QVERIFY2(problems.empty(), problems.empty() ? "" : problems.front().c_str());
    QVERIFY(drawsEachWay());
    QCOMPARE(window->undoSteps(), size_t(1));
    QVERIFY(window->isModified());
    window->undo();
    QCOMPARE(int(mesh.num_edges()), 12);
    window->setMode(MainWindow::NormalMode);
  }

  // Collapse Selected Edges with every edge of a model selected, with the
  // cleanup on and off; then draw, save and undo. Deleting the last
  // self-loop, whose two sides were faces of one corner each, left a face
  // without corners, and drawing it crashed.
  void collapsesEveryEdge_data() {
    QTest::addColumn<QString>("model");
    QTest::addColumn<bool>("cleanup");
    for ( const char *model : { "cube.obj", "icosahedron.obj", "soccerball.obj" } ) {
      QTest::newRow(qPrintable(QString(model) + ", cleanup")) << QString(model) << true;
      QTest::newRow(qPrintable(QString(model) + ", no cleanup")) << QString(model) << false;
    }
  }

  void collapsesEveryEdge() {
    QFETCH(QString, model);
    QFETCH(bool, cleanup);
    const bool setting = MainWindow::delete_edge_cleanup;
    auto restore = qScopeGuard([&] {
      MainWindow::delete_edge_cleanup = setting;
      window->setMode(MainWindow::NormalMode);
    });
    MainWindow::delete_edge_cleanup = cleanup;
    QVERIFY(window->openFile(QString(TOPMOD_MODELS) + "/" + model));
    const Counts original = counts();
    QVERIFY(original.faces > 0);
    window->setMode(MainWindow::SelectEdge);
    DLFLObject& mesh = window->mesh();
    for ( auto e = mesh.beginEdge(); e != mesh.endEdge(); ++e ) view->setSelectedEdge(*e);
    QAction *collapse = action("Collapse Selected Edges");
    QVERIFY(collapse);
    collapse->trigger();

    QCOMPARE(int(mesh.num_edges()), 0);
    for ( auto f = mesh.beginFace(); f != mesh.endFace(); ++f )
      QVERIFY2((*f)->size() > 0, "a face without corners");
    QVERIFY(drawsEachWay());
    QVERIFY(window->saveFile(dir.filePath("collapsed.obj")));
    window->undo();
    QCOMPARE(counts().faces, original.faces);
    QCOMPARE(counts().vertices, original.vertices);
    QVERIFY(drawsEachWay());
  }

  // Shift and a click add to the selection. The view took every click with
  // Shift for the camera, which moves with the middle button only.
  void shiftClickAddsToTheSelection() {
    window->setMode(MainWindow::SelectFace);
    click(middle() + QPoint(-20, 15));
    shiftClick(middle() + QPoint(20, 15));
    QCOMPARE(view->numSelectedFaces(), size_t(2));
    click(middle() + QPoint(0, -25));
    QCOMPARE(view->numSelectedFaces(), size_t(1));
    window->setMode(MainWindow::NormalMode);
  }

  // Connect Faces takes the second face with Shift held. The status bar says so.
  void connectFacesSaysToHoldShift() {
    statusBar()->clearMessage();
    window->setMode(MainWindow::ConnectFaces);
    QVERIFY2(statusBar()->currentMessage().contains("Shift"), qPrintable(statusBar()->currentMessage()));
    click(middle() + QPoint(-20, 15));
    QVERIFY2(statusBar()->currentMessage().contains("Shift"), qPrintable(statusBar()->currentMessage()));
    QCOMPARE(counts().faces, 6);
    shiftClick(middle() + QPoint(20, 15));
    // Two faces go, and a ring of four comes for each of the 10 segments
    QCOMPARE(counts().faces, 6 - 2 + 4*10);
    window->setMode(MainWindow::NormalMode);
  }

  // Crust mode punches a hole where the user clicks, also after an undo or a
  // redo. Those read the mesh back with new IDs, and the holes stopped working.
  void punchesHolesAfterAnUndo() {
    const QPoint top = middle() + QPoint(0, -25);
    window->crustModeling1();
    QCOMPARE(counts().faces, 12);
    click(top);
    QCOMPARE(counts().faces, 14);
    window->undo();
    QCOMPARE(counts().faces, 12);
    click(top);
    QCOMPARE(counts().faces, 14);
    window->undo();
    window->redo();
    QCOMPARE(counts().faces, 14);

    // The face opposite the hole, so that the two make a ring: turn the view
    // until the bottom of the cube shows
    DLFLFacePtr bottom = nullptr;
    for ( auto f = window->mesh().beginFace(); f != window->mesh().endFace(); ++f )
      if ( !bottom || (*f)->geomCentroid()[1] < bottom->geomCentroid()[1] ) bottom = *f;
    QPoint at(-1, -1);
    for ( int i = 0; i < 12 && at.x() < 0; i++ ) {
      GLdouble model[16], proj[16], x, y, z; GLint area[4];
      view->getView(model, proj, area);
      const Vector3d c = bottom->geomCentroid();
      gluProject(c[0], c[1], c[2], model, proj, area, &x, &y, &z);
      if ( view->selectFace(qRound(x), qRound(y)) == bottom ) { at = QPoint(qRound(x), view->height() - qRound(y)); break; }
      QTest::mousePress(view, Qt::MiddleButton, Qt::NoModifier, middle());
      QMouseEvent move(QEvent::MouseMove, QPointF(middle() + QPoint(0, -40)), view->mapToGlobal(QPointF(middle() + QPoint(0, -40))),
                       Qt::NoButton, Qt::MiddleButton, Qt::NoModifier);
      QApplication::sendEvent(view, &move);
      QTest::mouseRelease(view, Qt::MiddleButton, Qt::NoModifier, middle() + QPoint(0, -40));
    }
    QVERIFY2(at.x() >= 0, "the bottom of the cube doesn't show");
    click(at);
    QCOMPARE(counts().faces, 16);

    // Before the crust there is nothing to punch a hole into
    view->resetCamera();
    window->undo(); window->undo(); window->undo();
    QCOMPARE(counts().faces, 6);
    click(top);
    QCOMPARE(counts().faces, 6);
    window->setMode(MainWindow::NormalMode);
  }

  // After a hole the patches pointed into the faces that went, and drawing
  // them crashed
  void drawsAfterAHole() {
    window->crustModeling1();
    click(middle() + QPoint(0, -25));
    QCOMPARE(counts().faces, 14);
    QVERIFY(drawsEachWay());
    window->setMode(MainWindow::NormalMode);
  }

  // Each remeshing scheme that the window offers changes the cube. Two of
  // them were never written and did nothing.
  void everyRemeshingSchemeDoesSomething() {
    // It isn't a child of the window
    RemeshingMode *remeshing = nullptr;
    for ( QWidget *w : QApplication::allWidgets() )
      if ( RemeshingMode *r = qobject_cast<RemeshingMode*>(w) ) remeshing = r;
    QVERIFY(remeshing);
    QStringList idle;
    int schemes = 0;
    for ( QAction *action : remeshing->findChildren<QAction*>() ) {
      if ( action->menu() || action->isSeparator() ) continue;
      window->loadCube();
      action->trigger();
      window->performRemeshing();
      schemes++;
      if ( counts().faces == 6 && counts().vertices == 8 ) idle << action->text().remove('&');
    }
    QVERIFY(schemes > 30);
    QVERIFY2(idle.isEmpty(), qPrintable("do nothing: " + idle.join(", ")));
  }

  // The right mouse button opens a menu with the actions for the current mode.
  // The switch that picks them used to lack its case labels, so the menu had
  // the general actions only.
  QStringList rightClickMenu() {
    QTest::mousePress(view, Qt::RightButton, Qt::NoModifier, middle());
    QStringList texts;
    if ( QMenu *menu = qobject_cast<QMenu*>(QApplication::activePopupWidget()) ) {
      for ( QAction *action : menu->actions() ) texts << action->text().remove('&');
      menu->close();
    }
    QTest::mouseRelease(view, Qt::RightButton, Qt::NoModifier, middle());
    return texts;
  }

  void offersTheModesActions() {
    window->setMode(MainWindow::NormalMode);
    const QStringList normal = rightClickMenu();
    QVERIFY(normal.contains("Select All"));
    QVERIFY(!normal.contains("Subdivide Selected Faces"));
    window->setMode(MainWindow::SelectFace);
    const QStringList faces = rightClickMenu();
    QVERIFY(faces.contains("Subdivide Selected Faces"));
    QVERIFY(faces.contains("Paint Selected Faces"));
    window->setMode(MainWindow::SelectEdge);
    QVERIFY(rightClickMenu().contains("Subdivide Selected Edges"));
    window->setMode(MainWindow::NormalMode);
  }

  void picksManyAtOnce() {
    // More hits than fit in the first buffer: 2048
    for ( int i = 0; i < 4; i++ ) window->subdivideCatmullClark();
    const Counts c = counts();
    QCOMPARE(c.faces, 6*4*4*4*4);
    QCOMPARE(int(view->selectFaces(middle().x(), middle().y(), view->width(), view->height()).size()), c.faces);
  }

  void extrudeUndoRedo() {
    window->setMode(MainWindow::ExtrudeFace);
    click(middle() + QPoint(0, -25));
    QCOMPARE(view->numSelectedFaces(), 1);
    window->performExtrusion();
    QCOMPARE(counts().vertices, 12);
    QCOMPARE(counts().faces, 10);
    window->undo();
    QCOMPARE(counts().vertices, 8);
    QCOMPARE(counts().faces, 6);
    window->redo();
    QCOMPARE(counts().faces, 10);
  }

  // File > New with something selected. The selection pointed into the old
  // mesh, so the next drawing used freed memory.
  void newFileForgetsTheSelection_data() {
    QTest::addColumn<int>("mode");
    QTest::newRow("vertex") << int(MainWindow::SelectVertex);
    QTest::newRow("edge") << int(MainWindow::SelectEdge);
    QTest::newRow("face") << int(MainWindow::SelectFace);
    QTest::newRow("corner") << int(MainWindow::SelectCorner);
  }

  void newFileForgetsTheSelection() {
    QFETCH(int, mode);
    window->setMode(MainWindow::Mode(mode));
    // In Select Corner, the corner is selected while the button is down only
    const bool corner = mode == MainWindow::SelectCorner;
    const QPoint at = corner ? nearACorner() : mode == MainWindow::SelectFace ? middle() + QPoint(0, -25) : middle();
    if ( corner ) QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, at);
    else click(at);
    const size_t selected = view->numSelectedVertices() + view->numSelectedEdges()
      + view->numSelectedFaces() + view->numSelectedCorners();
    QVERIFY(selected > 0);
    if ( corner ) QVERIFY(view->numSelectedCorners() > 0);
    window->newFile();
    QCOMPARE(counts().faces, 0);
    QCOMPARE(int(view->numSelectedVertices()), 0);
    QCOMPARE(int(view->numSelectedEdges()), 0);
    QCOMPARE(int(view->numSelectedFaces()), 0);
    QCOMPARE(int(view->numSelectedCorners()), 0);
    QVERIFY(drawsEachWay());
    if ( corner ) QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, at);
    window->setMode(MainWindow::NormalMode);
  }

  // Every bit of the model comes back, however small or large it is, also after
  // as many undos and redos as are kept
  void undoIsExact_data() {
    QTest::addColumn<double>("size");
    QTest::newRow("0.0001") << 0.0001;
    QTest::newRow("1") << 1.0;
    QTest::newRow("1000000") << 1000000.0;
  }

  void undoIsExact() {
    QFETCH(double, size);
    meshcheck::fillWithDigits(window->mesh(), size);
    std::vector<std::string> states { meshcheck::exactly(window->mesh()) };
    for ( int i = 0; i < 20; i++ ) {
      if ( i < 3 ) window->subdivideCatmullClark();
      else if ( i % 2 ) window->smoothMesh();
      else window->spheralizeObject();
      states.push_back(meshcheck::exactly(window->mesh()));
    }
    QCOMPARE(window->undoSteps(), size_t(20));
    for ( int round = 0; round < 2; round++ ) {
      for ( int i = 19; i >= 0; i-- ) { window->undo(); QVERIFY2(meshcheck::exactly(window->mesh()) == states[i], qPrintable(QString("undo to %1").arg(i))); }
      for ( int i = 1; i <= 20; i++ ) { window->redo(); QVERIFY2(meshcheck::exactly(window->mesh()) == states[i], qPrintable(QString("redo to %1").arg(i))); }
    }
    // One step, 20 times
    for ( int i = 0; i < 20; i++ ) { window->undo(); window->redo(); }
    QVERIFY(meshcheck::exactly(window->mesh()) == states[20]);
  }

  // The same after saving and opening, and the file and the model are the same too
  void undoAfterSavingIsExact_data() {
    QTest::addColumn<QString>("type");
    QTest::addColumn<double>("size");
    for ( const char *type : { "obj", "dlfl" } )
      for ( const double size : { 0.0001, 1.0, 1000000.0 } )
        QTest::newRow(qPrintable(QString("%1 %2").arg(type).arg(size))) << QString(type) << size;
  }

  void undoAfterSavingIsExact() {
    QFETCH(QString, type);
    QFETCH(double, size);
    const QString file = dir.filePath("exact." + type), materials = dir.filePath("exact.mtl");
    window->mesh().addMaterial(RGBColor(0.1, 0.2, 1/3.0));
    meshcheck::fillWithDigits(window->mesh(), size);
    (*std::next(window->mesh().beginMaterial(), 3))->setName("another"); // or the file has to give it another name
    window->subdivideCatmullClark();
    const std::string model = meshcheck::exactly(window->mesh());
    QVERIFY(window->saveFile(file));
    const QByteArray first = contents(file), firstMaterials = contents(materials);
    QVERIFY(window->openFile(file));
    QVERIFY(type == "obj" || meshcheck::exactly(window->mesh()) == model); // .obj has no order of the edges
    const std::string opened = meshcheck::exactly(window->mesh());
    for ( int i = 0; i < 3; i++ ) window->smoothMesh();
    for ( int i = 0; i < 3; i++ ) window->undo();
    QVERIFY(meshcheck::exactly(window->mesh()) == opened);
    QVERIFY(window->saveFile(file));
    QVERIFY(contents(file) == first);
    QVERIFY(contents(materials) == firstMaterials);
    // And back to before the file was opened
    window->undo();
    QVERIFY(meshcheck::exactly(window->mesh()) == model);
  }

  // A tool, its undo and its redo on every kind of model that there can be
  void undoesAnyModel_data() {
    QTest::addColumn<QString>("kind");
    for ( const char *kind : { "empty", "points without faces", "a face with 1 corner", "faces with 2 corners", "a spike",
                               "a face with a hole", "open edges", "damaged" } )
      QTest::newRow(kind) << QString(kind);
  }

  void undoesAnyModel() {
    QFETCH(QString, kind);
    DLFLObject& o = window->mesh();
    window->clearSelected();
    if ( kind == "a face with a hole" ) DLFL::insertEdge(&o, (*o.beginFace())->front(), (*std::prev(o.endFace()))->front());
    else if ( kind == "a spike" )
      DLFL::buildMesh(o, { Vector3d(0,0,0), Vector3d(4,0,0), Vector3d(0,4,0), Vector3d(1,1,0) }, { {0,3,0,1,2}, {0,2,1} });
    else if ( kind == "open edges" )
      DLFL::buildMesh(o, { Vector3d(0,0,0), Vector3d(4,0,0), Vector3d(0,4,0), Vector3d(1,1,0) }, { {0,1,3}, {1,2,3} });
    else if ( kind != "damaged" ) {
      o.reset();
      if ( kind == "points without faces" ) { o.addVertexPtr(new DLFL::DLFLVertex(1, 0, 0)); o.addVertexPtr(new DLFL::DLFLVertex(0, 1, 0)); }
      if ( kind == "a face with 1 corner" ) o.createPointSphere(Vector3d(1, 0, 0));
      if ( kind == "faces with 2 corners" ) o.createFace({ Vector3d(0, 0, 0), Vector3d(1, 0, 0) });
    } else { // an edge that runs to a corner of another edge
      DLFLEdgePtr a = o.firstEdge(), b = o.lastEdge();
      a->setFaceVertexPtr2(b->getFaceVertexPtr2(), false);
      QVERIFY(!meshcheck::problems(o).empty());
    }
    meshcheck::fillWithDigits(o);
    view->recomputePatches();
    view->recomputeNormals();
    const std::string before = meshcheck::exactly(o);
    const int f = faces();
    QVERIFY(window->undoPush());
    // What changes the points and the materials of any model
    for ( auto v = o.beginVertex(); v != o.endVertex(); ++v ) (*v)->coords += Vector3d(1/3.0, 0, 0);
    o.addMaterial(RGBColor(0, 1/3.0, 0));
    view->recomputeNormals();
    const std::string after = meshcheck::exactly(o);
    for ( int i = 0; i < 3; i++ ) {
      window->undo();
      QCOMPARE(faces(), f);
      QVERIFY(meshcheck::exactly(o) == before);
      QVERIFY(!view->grabFramebuffer().isNull());
      window->redo();
      QVERIFY(meshcheck::exactly(o) == after);
      QVERIFY(!view->grabFramebuffer().isNull());
    }
  }

  // The boxes under Transforms: the position, and then the scale
  QList<QDoubleSpinBox*> transformBoxes() { return window->mBasicsMode->mTransformsWidget->findChildren<QDoubleSpinBox*>(); }
  void setTransforms(const QList<double>& values) {
    const auto boxes = transformBoxes();
    for ( int i = 0; i < 6; i++ ) boxes[i]->setValue(values[i]);
  }
  // In the boxes, in the model and in what is drawn
  void hasTransforms(const QList<double>& values) {
    const auto boxes = transformBoxes();
    QCOMPARE(boxes.size(), 6);
    const DLFLObject& o = window->mesh();
    for ( int i = 0; i < 6; i++ ) {
      QCOMPARE(boxes[i]->value(), values[i]);
      QCOMPARE(i < 3 ? o.position[i] : o.scale_factor[i - 3], values[i]);
      QCOMPARE(i < 3 ? DLFLObject::tr.transform[i][3] : DLFLObject::tr.transform[i - 3][i - 3], values[i]);
    }
  }

  // Undo and redo give back the position and the scale that aren't frozen
  void undoGivesBackTheTransforms() {
    const QList<double> none = { 0, 0, 0, 1, 1, 1 }, a = { 1.5, -2, 0.125, 2, 1, 0.5 }, b = { 0, 3, 7.25, 1, 4, 1 };
    hasTransforms(none);
    setTransforms(a);
    hasTransforms(a);
    QCOMPARE(window->undoSteps(), size_t(0)); // turning a box makes none
    const std::string cube = meshcheck::exactly(window->mesh());
    window->smoothMesh();
    hasTransforms(a);
    setTransforms(b);
    window->smoothMesh();
    setTransforms(none);
    window->undo(); hasTransforms(b);
    window->undo(); hasTransforms(a);
    QVERIFY(meshcheck::exactly(window->mesh()) == cube);
    window->redo(); hasTransforms(b);
    window->redo(); hasTransforms(none);
    window->undo(); window->undo(); hasTransforms(a);
    if ( QTest::currentTestFailed() ) return;
    // A rotation, which has no box
    Quaternion turn;
    turn.setAxisAndAngle(Vector3d(0, 0, 1), 0.5);
    window->mesh().rotation = turn;
    window->mesh().transform();
    const Matrix4x4 shown = DLFLObject::tr.matrix();
    window->smoothMesh();
    window->mesh().rotation.reset();
    window->mesh().transform();
    window->undo();
    for ( int i = 0; i < 4; i++ ) {
      QCOMPARE(window->mesh().rotation[i], turn[i]);
      for ( int j = 0; j < 4; j++ ) QCOMPARE(DLFLObject::tr.transform[i][j], shown[i][j]);
    }
  }
  // Another model starts without them, and the undo gives them back with the old model
  void anotherModelHasNoTransforms() {
    const QList<double> none = { 0, 0, 0, 1, 1, 1 }, a = { 1.5, -2, 0.125, 2, 1, 0.5 };
    setTransforms(a);
    window->setModified(false);
    window->loadTetrahedron();
    hasTransforms(none);
    window->undo();
    hasTransforms(a);
    window->setModified(false);
    window->newFile();
    hasTransforms(none);
  }
  // These make the model all over again
  void toolsKeepTheTransforms() {
    const QList<double> a = { 1.5, -2, 0.125, 2, 1, 0.5 };
    setTransforms(a);
    const auto keep = [&](const std::function<void()>& tool) { tool(); hasTransforms(a); window->undo(); hasTransforms(a); };
    keep([this]() { window->makeWireframeWithColumns(); });
    keep([this]() { DLFL::createDual(&window->mesh(), false); window->undoPush(); });
  }

  // Freezing moves the points and sets the values back. It is an undo step, which gives
  // back both, and the model is modified.
  void freezeIsAnUndoStep() {
    const QList<double> none = { 0, 0, 0, 1, 1, 1 }, a = { 1.5, -2, 0.125, 2, 1, 0.5 };
    setTransforms(a);
    QVERIFY(!window->isModified());
    const std::string before = meshcheck::exactly(window->mesh());
    std::vector<Vector3d> places;
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v )
      places.push_back(Vector3d((*v)->coords[0]*2 + 1.5, (*v)->coords[1] - 2, (*v)->coords[2]*0.5 + 0.125));
    for ( QPushButton *button : window->mBasicsMode->mTransformsWidget->findChildren<QPushButton*>() ) button->click();
    hasTransforms(none);
    QCOMPARE(window->undoSteps(), size_t(1));
    QVERIFY(window->isModified());
    size_t i = 0;
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) QVERIFY(norm((*v)->coords - places[i++]) < 1e-12);
    const std::string after = meshcheck::exactly(window->mesh());
    // A second time moves nothing
    window->freezeTransforms();
    QVERIFY(meshcheck::exactly(window->mesh()) == after);
    window->undo();
    window->undo();
    hasTransforms(a);
    QVERIFY(meshcheck::exactly(window->mesh()) == before);
    QVERIFY(!window->isModified());
    window->redo();
    hasTransforms(none);
    QVERIFY(meshcheck::exactly(window->mesh()) == after);
  }

  void hasLimits(double high, double step, int decimals, const char *when) {
    const QList<QDoubleSpinBox*> boxes = thicknessBoxes();
    QCOMPARE(boxes.size(), 5);
    for ( int i = 0; i < 5; i++ ) {
      const QDoubleSpinBox *box = boxes[i];
      const QByteArray what = QByteArray(when) + ", box " + QByteArray::number(i) + ": " + QByteArray::number(box->minimum()) + " to "
        + QByteArray::number(box->maximum()) + ", step " + QByteArray::number(box->singleStep()) + ", digits " + QByteArray::number(box->decimals());
      QVERIFY2(std::fabs(box->maximum() - high) < 1e-3 && box->minimum() == (i == 0 ? -box->maximum() : 0), what);
      QVERIFY2(std::fabs(box->singleStep() - step) < 1e-9*step && box->decimals() == decimals, what);
    }
  }
  // A cube with sides of this length, from a file
  void openCube(double size) {
    QByteArray text;
    for ( int i = 0; i < 8; i++ ) {
      text += 'v';
      for ( int k = 0; k < 3; k++ ) text += ' ' + QByteArray::number(i >> k & 1 ? size : 0, 'g', 17);
      text += '\n';
    }
    text += "f 1 3 4 2\nf 5 6 8 7\nf 1 2 6 5\nf 3 7 8 4\nf 1 5 7 3\nf 2 4 8 6\n";
    window->setModified(false);
    QVERIFY(window->openFile(writeText("sized.obj", text)));
  }

  void limitsFollowTheSize_data() {
    QTest::addColumn<double>("size");
    QTest::addColumn<double>("high");
    QTest::addColumn<double>("step");
    QTest::addColumn<int>("decimals");
    QTest::newRow("0.001") << 0.001 << 1.0 << 0.00001 << 6;
    QTest::newRow("0.004") << 0.004 << 1.0 << 0.00005 << 6;
    QTest::newRow("0.05") << 0.05 << 1.0 << 0.0005 << 5;
    QTest::newRow("0.1") << 0.1 << 1.0 << 0.001 << 3;
    QTest::newRow("0.2") << 0.2 << 1.0 << 0.002 << 3;
    QTest::newRow("0.99") << 0.99 << 1.0 << 0.01 << 3;
    QTest::newRow("1") << 1.0 << 1.0 << 0.01 << 3;
    QTest::newRow("10") << 10.0 << 10.0 << 0.01 << 3;
    QTest::newRow("30") << 30.0 << 30.0 << 0.02 << 3;
    QTest::newRow("450") << 450.0 << 450.0 << 0.5 << 3;
    QTest::newRow("1000") << 1000.0 << 1000.0 << 1.0 << 3;
  }
  void limitsFollowTheSize() {
    QFETCH(double, size);
    QFETCH(double, high);
    QFETCH(double, step);
    QFETCH(int, decimals);
    openCube(size);
    hasLimits(high, step, decimals, "opened");
    if ( QTest::currentTestFailed() ) return;
    // A useful thickness can be typed
    const Thicknesses now(thicknessBoxes());
    for ( QDoubleSpinBox *box : now.boxes ) {
      box->selectAll();
      QTest::keyClicks(box, box->locale().toString(size/4, 'f', decimals).remove(box->locale().groupSeparator()));
      QVERIFY2(std::fabs(box->value() - size/4) <= 0.51*std::pow(10.0, -decimals), qPrintable(box->text()));
    }
    QCOMPARE(MainWindow::column_thickness, now.boxes[4]->value());
    // An arrow changes the value by the whole step: the box has the digits for it
    for ( QDoubleSpinBox *box : now.boxes ) {
      box->setValue(0);
      box->stepUp();
      QVERIFY2(std::fabs(box->value() - step) < 1e-9*step, qPrintable(box->text()));
      QVERIFY2(std::fabs(box->locale().toDouble(box->text()) - step) < 1e-9*step, qPrintable(box->text()));
    }
  }

  // After each thing that changes the model
  void limitsAreNeverOld() {
    hasLimits(2, 0.01, 3, "the cube"); // from -1 to 1
    setTransforms({ 0, 0, 0, 10, 1, 1 });
    window->freezeTransforms();
    hasLimits(20, 0.02, 3, "freeze");
    window->undo();
    hasLimits(2, 0.01, 3, "undo");
    window->redo();
    hasLimits(20, 0.02, 3, "redo");
    const auto side = [this]() {
      Vector3d low, high;
      window->mesh().boundingBox(low, high);
      return std::max({ high[0] - low[0], high[1] - low[1], high[2] - low[2] });
    };
    window->smoothMesh();
    QVERIFY2(side() > 10 && side() < 19, qPrintable(QString::number(side())));
    hasLimits(side(), 0.01, 3, "a tool");
    // A vertex that was dragged, when the mouse lets it go
    window->setMode(MainWindow::EditVertex);
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, QPoint(3, 3));
    QVERIFY(window->undoPush());
    (*window->mesh().beginVertex())->coords[1] = 500;
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, QPoint(3, 3));
    window->setMode(MainWindow::NormalMode);
    QVERIFY(side() > 490);
    hasLimits(side(), 0.5, 3, "a dragged vertex");
    window->setModified(false);
    window->newFile();
    QCOMPARE(faces(), 0);
    hasLimits(1, 0.01, 3, "a new file");
    window->loadCube();
    hasLimits(2, 0.01, 3, "a primitive");
    // The points are only looked at when the model is in another state
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) (*v)->coords *= 100;
    view->recomputeNormals();
    hasLimits(2, 0.01, 3, "the same state");
  }

  // A value stays as it was set, also above the limit and with more digits than usual
  void limitsKeepTheValues() {
    const Thicknesses now(thicknessBoxes());
    openCube(1000);
    const QList<double> large = { -300, 200, 150.125, 40, 30 };
    for ( int i = 0; i < 5; i++ ) now.boxes[i]->setValue(large[i]);
    openCube(1);
    for ( int i = 0; i < 5; i++ ) QCOMPARE(now.boxes[i]->value(), large[i]);
    QCOMPARE(now.boxes[0]->minimum(), -300.0);
    QCOMPARE(now.boxes[0]->maximum(), 1.0);
    QCOMPARE(now.boxes[4]->maximum(), 30.0);
    QCOMPARE(MainWindow::crust_thickness, -300.0);
    QCOMPARE(MainWindow::column_thickness, 30.0);
    openCube(0.001);
    for ( int i = 0; i < 5; i++ ) QCOMPARE(now.boxes[i]->value(), large[i]);
    for ( QDoubleSpinBox *box : now.boxes ) box->setValue(0.00025);
    openCube(1000);
    for ( QDoubleSpinBox *box : now.boxes ) { QCOMPARE(box->value(), 0.00025); QCOMPARE(box->maximum(), 1000.0); }
    QCOMPARE(MainWindow::wireframe2_width, 0.00025);
    // With a usual value the limits are the usual ones again
    for ( QDoubleSpinBox *box : now.boxes ) box->setValue(0.25);
    openCube(1);
    hasLimits(1, 0.01, 3, "a usual value");
  }

  // Columns of 30 on a model of 1,000, as a user makes them
  void largeColumnsWithTheButton() {
    const Thicknesses now(thicknessBoxes());
    openCube(1000);
    now.boxes[4]->setValue(30);
    QCOMPARE(now.boxes[4]->value(), 30.0);
    Answer answer(QMessageBox::Ok);
    const auto buttons = window->mHighgenusMode->mColumnModelingWidget->findChildren<QPushButton*>();
    QCOMPARE(buttons.size(), 1);
    buttons[0]->click();
    QVERIFY2(answer.told.isEmpty(), qPrintable(answer.told.join('\n')));
    QVERIFY(faces() > 6);
    QVERIFY(meshcheck::problems(window->mesh()).empty());
    Vector3d low, high;
    window->mesh().boundingBox(low, high);
    for ( int k = 0; k < 3; k++ )
      QVERIFY2(high[k] - low[k] > 1010 && high[k] - low[k] < 1070, qPrintable(QString::number(high[k] - low[k])));
    QVERIFY(now.boxes[4]->maximum() > 1010);
    window->undo();
    QCOMPARE(faces(), 6);
    QCOMPARE(now.boxes[4]->maximum(), 1000.0);
  }

  // A tool that can't make its result says so, and the model, undo, redo and the
  // mark of a modified model stay as they were
  void impossibleToolsChangeNothing_data() {
    QTest::addColumn<QString>("model");
    QTest::addColumn<int>("tool");
    QTest::addColumn<QString>("text");
    QTest::newRow("columns") << "folded" << 0 << DLFL::noColumnsText;
    QTest::newRow("hull") << "flat" << 1 << DLFL::noHullText;
    QTest::newRow("dual hull") << "flat" << 2 << DLFL::noHullText;
    QTest::newRow("connect") << "flat" << 3 << DLFL::noConnectionText;
  }
  void impossibleToolsChangeNothing() {
    QFETCH(QString, model);
    QFETCH(int, tool);
    QFETCH(QString, text);
    DLFLObject& o = window->mesh();
    // A step to undo and one to redo, and a model that isn't modified
    window->smoothMesh();
    window->smoothMesh();
    window->undo();
    if ( model == "flat" ) for ( auto v = o.beginVertex(); v != o.endVertex(); ++v ) (*v)->coords[2] = 0;
    else {
      DLFLVertexPtr a, b;
      (*o.beginEdge())->getVertexPointers(a, b);
      a->coords = b->coords;
    }
    o.computeNormals();
    window->setModified(false);
    const std::string before = meshcheck::exactly(o);
    const size_t undo = window->undoSteps();
    const auto use = [&]() {
      if ( tool == 0 ) window->makeWireframeWithColumns();
      if ( tool == 1 ) window->createConvexHull();
      if ( tool == 2 ) window->createDualConvexHull();
      if ( tool == 3 ) {
        QScopedValueRollback<MainWindow::MFHAlgo> way(MainWindow::mfh_algo, MainWindow::ConvexHull);
        QScopedValueRollback<double> offset(MainWindow::mfh_extrude_dist, 0);
        QScopedValueRollback<bool> largest(MainWindow::mfh_use_max_offsets, false);
        window->getActive()->clearSelectedFaces();
        for ( auto f = o.beginFace(); f != o.endFace() && window->getActive()->numSelectedFaces() < 3; ++f )
          window->getActive()->setSelectedFace(int(window->getActive()->numSelectedFaces()), *f);
        window->createMultiFaceHandle();
      }
    };
    Answer answer(QMessageBox::Ok);
    use();
    QCOMPARE(answer.told, QStringList(text));
    QVERIFY(meshcheck::exactly(o) == before);
    QCOMPARE(window->undoSteps(), undo);
    QVERIFY(!window->isModified());
    window->redo();
    QCOMPARE(window->undoSteps(), undo + 1); // the step to redo was still there
  }

  // Without enough memory for the step, a tool, an undo and a redo change
  // nothing, and TopMod27 says why
  void saysWhenMemoryRunsOut() {
    meshcheck::fillWithDigits(window->mesh());
    window->smoothMesh();
    window->smoothMesh();
    window->undo();
    const std::string before = meshcheck::exactly(window->mesh());
    QCOMPARE(window->undoSteps(), size_t(1));
    QCOMPARE(window->redoSteps(), size_t(1));
    window->showModified(false);
    // How many allocations a step takes: one of those fails, not one of Qt or of the tool
    long long stores = failing::count;
    { const DLFL::StoredModel stored(window->mesh()); }
    stores = failing::count - stores;
    QVERIFY(stores > 5);
    const std::pair<const char*, std::function<void()>> uses[] = {
      { "tool", [this]() { window->smoothMesh(); } }, { "crust", [this]() { window->createCrust(false); } },
      { "undo", [this]() { window->undo(); } }, { "redo", [this]() { window->redo(); } },
      { "freeze", [this]() { window->freezeTransforms(); } },
      { "textures", [this]() { window->assignWholePictures(); } } };
    for ( const auto& use : uses )
      for ( const long long n : { 1LL, 3LL, stores } ) {
        Answer answer(QMessageBox::Ok);
        failing::after(n);
        use.second();
        const QByteArray what = QByteArray(use.first) + ", allocation " + QByteArray::number(n);
        QVERIFY2(failing::happened(), what);
        QVERIFY2(answer.told.size() == 1 && answer.told[0].contains("enough memory"), what);
        QVERIFY2(meshcheck::exactly(window->mesh()) == before, what);
        QVERIFY2(window->undoSteps() == 1 && window->redoSteps() == 1 && !window->isModified(), what);
      }
#ifdef WITH_PYTHON
    failing::after(2);
    const QString why = window->scriptChanging();
    QVERIFY(failing::happened());
    QVERIFY(why.contains("enough memory"));
    QCOMPARE(window->undoSteps(), size_t(1));
#endif
    // With memory again, all goes on
    window->redo();
    window->undo();
    QVERIFY(meshcheck::exactly(window->mesh()) == before);
    window->undo();
    QCOMPARE(window->undoSteps(), size_t(0));
  }

  void undoLimit() {
    // More steps than are kept
    for ( int i = 0; i < 30; i++ ) window->undoPush();
    for ( int i = 0; i < 40; i++ ) window->undo();
    QCOMPARE(counts().faces, 6);
  }

  void dragsAVertex() {
    window->setMode(MainWindow::EditVertex);
    DLFLVertexPtr vertex = view->selectVertex(middle().x(), view->height() - middle().y());
    QVERIFY(vertex != NULL);
    const Vector3d before = vertex->getCoords();
    // Find where it is on the screen
    GLdouble model[16], proj[16], x, y, z; GLint area[4];
    view->getView(model, proj, area);
    gluProject(before[0], before[1], before[2], model, proj, area, &x, &y, &z);
    const QPoint from(qRound(x), view->height() - qRound(y));
    QVERIFY(view->rect().contains(from));

    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, from);
    QMouseEvent move(QEvent::MouseMove, QPointF(from + QPoint(0, -40)), view->mapToGlobal(QPointF(from + QPoint(0, -40))),
                     Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QApplication::sendEvent(view, &move);
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, from + QPoint(0, -40));
    QVERIFY2(norm(vertex->getCoords() - before) > 0.1, "the vertex didn't move");
    gluProject(vertex->getCoords()[0], vertex->getCoords()[1], vertex->getCoords()[2], model, proj, area, &x, &y, &z);
    // The mouse grabs one of the three axes, so it follows only along that one
    QVERIFY2(view->height() - y < from.y() - 2, "the vertex didn't move up");
  }

  // Dragging with the middle button turns the view, as in the original TopMod
  void rotatesWithTheMiddleButton() {
    GLdouble before[16], after[16], proj[16]; GLint area[4];
    view->getView(before, proj, area);
    const QPoint from = middle(), to = middle() + QPoint(60, 0);
    QTest::mousePress(view, Qt::MiddleButton, Qt::NoModifier, from);
    QMouseEvent move(QEvent::MouseMove, QPointF(to), view->mapToGlobal(QPointF(to)),
                     Qt::NoButton, Qt::MiddleButton, Qt::NoModifier);
    QApplication::sendEvent(view, &move);
    QTest::mouseRelease(view, Qt::MiddleButton, Qt::NoModifier, to);
    view->getView(after, proj, area);
    double change = 0;
    for ( int i = 0; i < 16; i++ ) change += std::fabs(after[i] - before[i]);
    QVERIFY2(change > 0.1, "the view didn't turn");
  }

  // Presses the button, drags and releases it, with the keys held that the
  // modifiers name. The keys are pressed too, as the view asks the keyboard.
  void drag(Qt::MouseButton button, Qt::KeyboardModifiers modifiers, QPoint from, QPoint to, bool altGoesFirst = false) {
    if ( modifiers & Qt::ShiftModifier ) QTest::keyPress(view, Qt::Key_Shift, Qt::ShiftModifier);
    if ( modifiers & Qt::AltModifier ) QTest::keyPress(view, Qt::Key_Alt, modifiers);
    QTest::mousePress(view, button, modifiers, from);
    const Qt::KeyboardModifiers left = altGoesFirst ? modifiers & ~Qt::AltModifier : modifiers;
    if ( altGoesFirst ) QTest::keyRelease(view, Qt::Key_Alt, left);
    QMouseEvent move(QEvent::MouseMove, QPointF(to), view->mapToGlobal(QPointF(to)), Qt::NoButton, button, left);
    QApplication::sendEvent(view, &move);
    QTest::mouseRelease(view, button, left, to);
    if ( left & Qt::AltModifier ) QTest::keyRelease(view, Qt::Key_Alt, modifiers & ~Qt::AltModifier);
    if ( modifiers & Qt::ShiftModifier ) QTest::keyRelease(view, Qt::Key_Shift);
    QCoreApplication::processEvents();
  }

  QVector<double> camera() {
    GLdouble model[16], proj[16]; GLint area[4];
    view->getView(model, proj, area);
    return QVector<double>(model, model + 16);
  }

  static double change(const QVector<double>& a, const QVector<double>& b, int from, int to) {
    double sum = 0;
    for ( int i = from; i < to; i++ ) sum += std::fabs(a[i] - b[i]);
    return sum;
  }

  // Alt and the left button turn the view, and with Shift they move it, exactly
  // as the middle button does. Also when Alt is released before the button.
  void altDragsAsTheMiddleButton_data() {
    QTest::addColumn<bool>("shift");
    QTest::addColumn<bool>("altGoesFirst");
    QTest::newRow("turn") << false << false;
    QTest::newRow("turn, Alt released first") << false << true;
    QTest::newRow("move") << true << false;
    QTest::newRow("move, Alt released first") << true << true;
  }

  void altDragsAsTheMiddleButton() {
    QFETCH(bool, shift);
    QFETCH(bool, altGoesFirst);
    const Qt::KeyboardModifiers with = shift ? Qt::ShiftModifier : Qt::NoModifier;
    const QPoint from = middle(), to = middle() + QPoint(60, 25);
    const QVector<double> before = camera();
    drag(Qt::MiddleButton, with, from, to);
    const QVector<double> expected = camera();
    // The first twelve numbers are the direction, the others the place
    if ( shift ) {
      QVERIFY(change(before, expected, 0, 12) < 1e-4);
      QVERIFY2(change(before, expected, 12, 16) > 0.1, "the view didn't move");
    } else QVERIFY2(change(before, expected, 0, 12) > 0.1, "the view didn't turn");

    view->resetCamera();
    drag(Qt::LeftButton, with | Qt::AltModifier, from, to, altGoesFirst);
    QVERIFY2(change(camera(), expected, 0, 16) < 1e-4, "not as with the middle button");
    // It ends with the button
    QMouseEvent move(QEvent::MouseMove, QPointF(from), view->mapToGlobal(QPointF(from)),
                     Qt::NoButton, Qt::NoButton, Qt::NoModifier);
    QApplication::sendEvent(view, &move);
    QVERIFY(change(camera(), expected, 0, 16) < 1e-4);
  }

  // With Alt held, a click or a drag selects nothing and uses no tool. Some
  // tools work at the release of the button, on what is selected already.
  void altUsesNoTool_data() {
    QTest::addColumn<int>("mode");
    QTest::addColumn<bool>("altGoesFirst");
    const QList<QPair<const char *, int>> modes = {
      { "select a face", MainWindow::SelectFace }, { "select an edge", MainWindow::SelectEdge },
      { "select a vertex", MainWindow::SelectVertex }, { "extrude", MainWindow::ExtrudeFace },
      { "paint", MainWindow::PaintFace }, { "edit a vertex", MainWindow::EditVertex },
    };
    for ( const auto& mode : modes ) {
      QTest::newRow(mode.first) << mode.second << false;
      QTest::newRow(qPrintable(QString(mode.first) + ", Alt released first")) << mode.second << true;
    }
  }

  void altUsesNoTool() {
    QFETCH(int, mode);
    QFETCH(bool, altGoesFirst);
    auto restore = qScopeGuard([&] { window->setMode(MainWindow::NormalMode); });
    const QPoint at = mode == MainWindow::SelectEdge || mode == MainWindow::SelectVertex || mode == MainWindow::EditVertex
      ? middle() : middle() + QPoint(0, -25);
    const std::string before = model();
    auto selected = [&] {
      return view->numSelectedVertices() + view->numSelectedEdges() + view->numSelectedFaces() + view->numSelectedCorners()
        + ( view->getLocatorPtr()->getActiveVertex() ? 1 : 0 );
    };
    window->setMode(MainWindow::Mode(mode));
    for ( const Qt::KeyboardModifiers keys : { Qt::KeyboardModifiers(Qt::AltModifier), Qt::AltModifier | Qt::ShiftModifier } ) {
      drag(Qt::LeftButton, keys, at, at, altGoesFirst);
      drag(Qt::LeftButton, keys, at, at + QPoint(30, 0), altGoesFirst);
      view->resetCamera();
    }
    QCOMPARE(int(selected()), 0);

    // With something selected before
    view->setSelectedFace(*window->mesh().beginFace());
    drag(Qt::LeftButton, Qt::AltModifier, at, at, altGoesFirst);
    view->resetCamera();
    QCOMPARE(int(selected()), 1);
    QCOMPARE(window->undoSteps(), size_t(0));
    QVERIFY(!window->isModified());
    QVERIFY(model() == before);
    view->clearSelected();

    // And without Alt the tool works again
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, at);
    const int then = int(selected());
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, at);
    QVERIFY(then > 0);
  }

  // Alt pressed during a tool's drag leaves the drag to the tool
  void altLeavesAToolsDragAlone() {
    window->setMode(MainWindow::PaintFace);
    const QVector<double> before = camera();
    const QPoint at = middle() + QPoint(0, -25);
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, at);
    QCOMPARE(int(view->numSelectedFaces()), 1);
    QTest::keyPress(view, Qt::Key_Alt, Qt::NoModifier);
    QTest::mouseRelease(view, Qt::LeftButton, Qt::AltModifier, at);
    QTest::keyRelease(view, Qt::Key_Alt);
    QCOMPARE(window->undoSteps(), size_t(1)); // painted at the release
    QCOMPARE(int(view->numSelectedFaces()), 0);
    QVERIFY(change(camera(), before, 0, 16) < 1e-6);
    window->setMode(MainWindow::NormalMode);
  }

  // The keyboard repeats Alt while it is held after the drag. The menu bar took
  // that and the release for Alt alone, and the next key opened a menu.
  void altDragLeavesTheMenuBarAlone() {
    QMenuBar *bar = static_cast<QMainWindow*>(window)->menuBar();
    if ( !bar->style()->styleHint(QStyle::SH_MenuBar_AltKeyNavigation, nullptr, bar) )
      QSKIP("Alt doesn't open the menu bar here");
    auto repeatAlt = [this] {
      // Without the modifier: QKeyEvent adds that of the key itself
      QKeyEvent repeat(QEvent::ShortcutOverride, Qt::Key_Alt, Qt::NoModifier, QString(), true);
      repeat.ignore(); // as Qt sends it, so that it goes on to the window
      QApplication::sendEvent(view, &repeat);
    };
    QTest::keyPress(view, Qt::Key_Alt, Qt::NoModifier);
    QTest::mousePress(view, Qt::LeftButton, Qt::AltModifier, middle());
    QTest::mouseRelease(view, Qt::LeftButton, Qt::AltModifier, middle());
    repeatAlt();
    QTest::keyRelease(view, Qt::Key_Alt);
    QVERIFY2(!bar->activeAction(), "the menu bar waits for a key");

    // Alt alone still does it
    QTest::keyPress(view, Qt::Key_Alt, Qt::NoModifier);
    repeatAlt();
    QTest::keyRelease(view, Qt::Key_Alt);
    const bool opens = bar->activeAction();
    QTest::keyClick(bar, Qt::Key_Escape);
    QVERIFY(opens);
    QVERIFY(!bar->activeAction());
  }

  // The camera of a 2D view: Alt, Shift and the left button move it, as Shift
  // and the middle button do. It can't turn.
  void altMovesA2DView() {
    auto moved = [this](Qt::MouseButton button, Qt::KeyboardModifiers keys) {
      OrthoCamera camera('z');
      const Vector3d eye = camera.getEye(), center = camera.getCenter();
      // The camera asks the keyboard, which a key event sets here
      QTest::keyPress(view, Qt::Key_Shift, keys);
      camera.HandleMouseEvent(button, QEvent::MouseButtonPress, 100, 100);
      camera.HandleMouseMotion(160, 125, 400, 400);
      camera.HandleMouseEvent(button, QEvent::MouseButtonRelease, 160, 125);
      QTest::keyRelease(view, Qt::Key_Shift);
      camera.HandleMouseMotion(300, 300, 400, 400); // no longer
      const Vector3d by = camera.getCenter() - center;
      return norm(camera.getEye() - eye - by) < 1e-6 ? by : Vector3d(-1, -1, -1);
    };
    const Vector3d middleButton = moved(Qt::MiddleButton, Qt::ShiftModifier);
    QVERIFY(norm(middleButton - Vector3d(-1.5, 0.625, 0)) < 1e-5);
    QVERIFY(norm(moved(Qt::LeftButton, Qt::AltModifier | Qt::ShiftModifier) - middleButton) < 1e-6);
    QVERIFY(norm(moved(Qt::LeftButton, Qt::AltModifier)) < 1e-6);
    QVERIFY(norm(moved(Qt::LeftButton, Qt::ShiftModifier)) < 1e-6);
  }

  void savesAndReloads_data() {
    QTest::addColumn<QString>("name");
    QTest::newRow("obj") << "cube.obj";
    QTest::newRow("dlfl") << "cube.dlfl";
    QTest::newRow("upper case") << "CUBE.OBJ";
    QTest::newRow("dots and spaces") << "my cube v1.2.obj";
    QTest::newRow("accents") << QString::fromUtf8("mod\xc3\xa8le \xc3\xa9t\xc3\xa9.obj");
  }

  void savesAndReloads() {
    QFETCH(QString, name);
    name = dir.filePath(name);
    window->makeWireframe();
    const Counts c = counts();
    QVERIFY(c.faces > 6);
    QVERIFY(window->saveFile(name));
    QVERIFY(QFile::exists(name));
    window->loadCube();
    QCOMPARE(counts().faces, 6);
    window->openFile(name);
    QCOMPARE(counts().vertices, c.vertices);
    QCOMPARE(counts().faces, c.faces);
  }

  // The models that come with the program, as File > Open loads them
  void opensTheModels_data() {
    QTest::addColumn<QString>("name");
    const QDir models(TOPMOD_MODELS);
    const QStringList names = models.entryList({ "*.obj" }, QDir::Files, QDir::Name);
    QVERIFY(!names.isEmpty());
    for ( const QString& name : names ) QTest::newRow(qPrintable(name)) << models.filePath(name);
  }

  void opensTheModels() {
    QFETCH(QString, name);
    window->openFile(name);
    const Counts c = countsIn(name);
    QVERIFY(c.faces > 0);
    QCOMPARE(counts().faces, c.faces);
    QVERIFY(drawsEachWay());
  }

  // File > Save Patches writes every point of the curved patches with all its digits
  void savesPatchesExactly_data() { undoIsExact_data(); }
  void savesPatchesExactly() {
    QFETCH(double, size);
    meshcheck::fillWithDigits(window->mesh(), size);
    view->recomputeNormals();
    TMPatchObject patches(0);
    patches.makeIfOld(&window->mesh());
    std::vector<Vector3d> points;
    for ( const TMPatchFace *face : patches.list() )
      for ( const TMPatch& patch : face->patches() )
        for ( int i = 0; i < 4; i++ ) for ( int j = 0; j < 4; j++ ) points.push_back(patch.getControlPoint(j, i)); // which takes them the other way round
    QVERIFY(!points.empty());
    const QString name = dir.filePath("patches.obj");
    view->recomputePatches();
    window->writePatchOBJ(QFile::encodeName(name).constData());
    size_t n = 0;
    for ( const QByteArray& line : contents(name).split('\n') ) {
      if ( !line.startsWith("v ") ) continue;
      const QList<QByteArray> words = line.simplified().split(' ');
      QCOMPARE(words.size(), 4);
      QVERIFY(n < points.size());
      for ( int i = 0; i < 3; i++ ) QVERIFY2(words[i+1].toDouble() == points[n][i], line.constData());
      n++;
    }
    QCOMPARE(n, points.size());
  }

  // A file from File > Save Patches holds only points and curved surfaces, no
  // faces. Opening one crashed the release build, then gave an empty window.
  // Now TopMod27 says why it can't open it and keeps the model it has.
  void refusesSavedPatches() {
    const QString name = dir.filePath("patches.obj");
    window->writePatchOBJ(QFile::encodeName(name).constData());
    const Counts c = countsIn(name);
    QVERIFY(c.vertices > 0);
    QCOMPARE(c.faces, 0);
    const Counts before = counts();
    QVERIFY(before.faces > 0);
    QString told;
    QTimer timer;
    connect(&timer, &QTimer::timeout, this, [&told]() {
      if ( QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()) ) { told = box->text(); box->close(); }
    });
    timer.start(50);
    QVERIFY(!window->openFile(name));
    QVERIFY2(told.contains("curved surfaces"), qPrintable(told));
    QCOMPARE(counts().faces, before.faces);
    QCOMPARE(counts().vertices, before.vertices);
    QVERIFY(drawsEachWay());
  }

  void opensOtherFiles_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("faces");
    QTest::newRow("stl") << "cube.stl" << 12;
    QTest::newRow("ply") << "cube.ply" << 6;
    QTest::newRow("off") << "cube.off" << 6;
    QTest::newRow("upper case") << "CUBE.STL" << 12;
    QTest::newRow("accents") << QString::fromUtf8("mod\xc3\xa8le \xc3\xa9t\xc3\xa9.ply") << 6;
  }

  // Files of other programs open as OBJ files do: with their name, without the
  // mark, and as an undo step
  void opensOtherFiles() {
    QFETCH(QString, name);
    QFETCH(int, faces);
    window->makeWireframe();
    const int before = this->faces();
    window->setModified(false);
    const QString file = writeCube(name);
    const size_t steps = window->undoSteps();
    Answer answer(QMessageBox::Ok);
    window->loadFile(file); // as from the command line
    QVERIFY2(answer.told.isEmpty(), qPrintable(answer.told.join('\n')));
    QCOMPARE(this->faces(), faces);
    QCOMPARE(int(window->mesh().num_vertices()), 8);
    QCOMPARE(meshcheck::problems(window->mesh()).size(), size_t(0));
    QCOMPARE(window->curFile, name);
    QVERIFY(!window->isModified());
    QCOMPARE(window->undoSteps(), steps + 1);
    QVERIFY(drawsEachWay());
    window->subdivideCatmullClark();
    QCOMPARE(this->faces(), faces == 12 ? 36 : 24);
    window->undo();
    QCOMPARE(this->faces(), faces);
    window->undo();
    QCOMPARE(this->faces(), before);
  }

  // A damaged file says why, and the model, its name and its undo steps stay
  void refusesDamagedFiles_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<QString>("error");
    QTest::newRow("stl") << "bad.stl" << QByteArray("solid\nfacet normal 0 0 1\nouter loop\nvertex 0 0 0\nvertex 1") << "cut off";
    QTest::newRow("ply") << "bad.ply" << QByteArray("ply\nformat ascii 1.0\nelement vertex 99999999999\nproperty float x\nend_header\n") << "can't hold";
    QTest::newRow("off") << "bad.off" << QByteArray("OFF\n3 1 0\n0 0 0\n1 0 0\n0 1 0\n3 0 1 3\n") << "Face 0 uses point 3";
    QTest::newRow("empty") << "empty.stl" << QByteArray() << "The file is empty";
  }

  void refusesDamagedFiles() {
    QFETCH(QString, name);
    QFETCH(QByteArray, text);
    QFETCH(QString, error);
    window->makeWireframe();
    const std::string before = model();
    const size_t steps = window->undoSteps();
    const QString file = writeText(name, text);
    {
      Answer answer(QMessageBox::Ok);
      QVERIFY(!window->openFile(file));
      QCOMPARE(answer.told.size(), 1);
      QVERIFY2(answer.told.first().contains(error), qPrintable(answer.told.first()));
    }
    QVERIFY(model() == before);
    QCOMPARE(window->undoSteps(), steps);
    QCOMPARE(window->curFile, QString("cube.obj"));
    QVERIFY(window->isModified());
  }

  // Opening a file asks about the changes to the model it replaces, and only
  // then: an unchanged model goes without a question
  void asksBeforeAnOpen() {
    const QString a = copyModel("cube.obj", "a.obj"), b = copyModel("tetrahedron.obj", "b.obj");
    {
      Answer answer(QMessageBox::Cancel);
      QVERIFY(window->openFile(a));
      QVERIFY2(answer.told.isEmpty(), qPrintable(answer.told.join('\n')));
    }
    window->makeWireframe();
    const int changed = faces();
    {
      Answer answer(QMessageBox::Yes);
      QVERIFY(window->openFile(b));
      QCOMPARE(answer.told.size(), 1);
      QVERIFY2(answer.told.first().contains("modified"), qPrintable(answer.told.first()));
    }
    // Yes saved the changes, to the file that the model came from
    QCOMPARE(countsIn(a).faces, changed);
    QCOMPARE(window->curFile, QString("b.obj"));
    QCOMPARE(faces(), countsIn(b).faces);
    QVERIFY(!window->isModified());
  }

  // Cancel keeps the model, its name and its undo steps
  void cancelKeepsTheModel() {
    const QString b = copyModel("tetrahedron.obj", "b.obj");
    window->makeWireframe();
    const int changed = faces();
    const size_t steps = window->undoSteps();
    const QString name = window->curFile, title = window->windowTitle();
    {
      Answer answer(QMessageBox::Cancel);
      QVERIFY(!window->openFile(b));
      QCOMPARE(answer.told.size(), 1);
    }
    QCOMPARE(faces(), changed);
    QCOMPARE(window->undoSteps(), steps);
    QCOMPARE(window->curFile, name);
    QCOMPARE(window->windowTitle(), title);
    QVERIFY(window->isModified());
  }

  // An undo across an open gives back the file name with the model, so that
  // Save writes the model to its own file and not over the one opened after
  void undoAcrossAnOpenGivesBackTheFile() {
    const QString a = copyModel("cube.obj", "a.obj"), b = copyModel("tetrahedron.obj", "b.obj");
    const QByteArray original = contents(b);
    QVERIFY(!original.isEmpty());
    QVERIFY(window->openFile(a));
    window->makeWireframe();
    const int changed = faces();
    const std::string exact = meshcheck::exactly(window->mesh());
    {
      Answer answer(QMessageBox::No);
      QVERIFY(window->openFile(b));
      QCOMPARE(answer.told.size(), 1);
    }
    QCOMPARE(window->curFile, QString("b.obj"));
    window->undo();
    QCOMPARE(faces(), changed);
    QVERIFY(meshcheck::exactly(window->mesh()) == exact);
    QCOMPARE(window->curFile, QString("a.obj"));
    QVERIFY(window->windowTitle().startsWith("a.obj"));
    QVERIFY(window->isModified());
    QVERIFY(window->saveFile());
    QCOMPARE(contents(b), original);
    QCOMPARE(countsIn(a).faces, changed);
    // Redo gives back the other file, with its name
    window->redo();
    QCOMPARE(window->curFile, QString("b.obj"));
    QCOMPARE(faces(), countsIn(b).faces);
    // Further back, before the open of a.obj, is the cube, which has no file
    // of its own
    for ( int i = 0; i < 3; i++ ) window->undo();
    QCOMPARE(window->curFile, QString("cube.obj"));
    {
      // Save asks for a name
      bool asked = false;
      QTimer timer;
      connect(&timer, &QTimer::timeout, this, [&asked]() {
        if ( QFileDialog *d = qobject_cast<QFileDialog*>(QApplication::activeModalWidget()) ) { asked = true; d->reject(); }
      });
      timer.start(50);
      QVERIFY(!window->saveFile());
      QVERIFY(asked);
    }
    QCOMPARE(contents(b), original);
  }

  // Save As takes the steps of the model along to the new name: an undo after
  // it doesn't go back to writing to the old file
  void undoAfterSaveAsKeepsTheNewName() {
    const QString a = copyModel("cube.obj", "a.obj"), c = dir.filePath("c.obj");
    const QByteArray original = contents(a);
    QVERIFY(window->openFile(a));
    window->makeWireframe();
    QVERIFY(window->saveFile(c));
    window->undo();
    QCOMPARE(window->curFile, QString("c.obj"));
    QVERIFY(window->saveFile());
    QCOMPARE(contents(a), original);
    QCOMPARE(countsIn(c).faces, countsIn(a).faces);
  }

  // After File > New, Save asks for a name instead of writing the empty model
  // over the file of the last one
  void newFileIsUntitled() {
    const QString a = copyModel("cube.obj", "a.obj");
    QVERIFY(window->openFile(a));
    window->newFile();
    QCOMPARE(window->curFile, QString("untitled"));
    QVERIFY(window->windowTitle().startsWith("untitled"));
  }

  // A primitive replaces the model as a file does: Cancel keeps the model, its
  // name and its undo steps. An unchanged model goes without a question, and
  // the primitive can be undone either way.
  void primitiveAsksFirst_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("file");
    QTest::newRow("cube") << "Cube" << "cube.obj";
    QTest::newRow("octahedron") << "Octahedron" << "octahedron.obj";
    QTest::newRow("tetrahedron") << "Tetrahedron" << "tetrahedron.obj";
    QTest::newRow("dodecahedron") << "Dodecahedron" << "dodecahedron.obj";
    QTest::newRow("icosahedron") << "Icosahedron" << "icosahedron.obj";
    QTest::newRow("soccer ball") << "Soccer ball" << "soccerball.obj";
    QTest::newRow("geodesic dome") << "Geodesic Dome" << "geodesic.obj";
  }
  void primitiveAsksFirst() {
    QFETCH(QString, name);
    QFETCH(QString, file);
    QAction *act = action(name);
    QVERIFY(act);
    const QString a = copyModel("tetrahedron.obj", "a.obj");
    QVERIFY(window->openFile(a));
    window->makeWireframe();
    const std::string changed = model();
    const size_t points = window->mesh().num_vertices(), sides = window->mesh().num_faces();
    const size_t steps = window->undoSteps();
    {
      Answer answer(QMessageBox::Cancel);
      act->trigger();
      QCOMPARE(answer.told.size(), 1);
      QVERIFY2(answer.told.first().contains("modified"), qPrintable(answer.told.first()));
    }
    QVERIFY(model() == changed);
    QCOMPARE(window->undoSteps(), steps);
    QCOMPARE(window->curFile, QString("a.obj"));
    QVERIFY(window->isModified());

    QVERIFY(window->saveFile(a));
    {
      Answer answer(QMessageBox::Cancel);
      act->trigger();
      QVERIFY2(answer.told.isEmpty(), qPrintable(answer.told.join('\n')));
    }
    QCOMPARE(window->curFile, file);
    QVERIFY(model() != changed);
    QVERIFY(!window->isModified());
    QCOMPARE(window->undoSteps(), steps + 1);
    // Read back from the undo step, with new IDs
    window->undo();
    QCOMPARE(window->mesh().num_vertices(), points);
    QCOMPARE(window->mesh().num_faces(), sides);
    QCOMPARE(window->curFile, QString("a.obj"));
  }

  // After an undo or redo the model is modified unless it is the one last
  // saved or opened, as the file holds it
  void undoComparesWithTheFile() {
    const QString a = copyModel("cube.obj", "a.obj");
    QVERIFY(window->openFile(a));
    window->clearUndoList();
    window->makeWireframe();
    QVERIFY(window->saveFile(a));
    // Back at the start: the model as it was opened, which isn't in the file now
    window->undo();
    QCOMPARE(window->undoSteps(), size_t(0));
    QCOMPARE(faces(), 6);
    QCOMPARE(window->curFile, QString("a.obj"));
    QVERIFY(window->isModified());
    window->redo();
    QVERIFY(!window->isModified());

    // A save between the steps
    window->makeWireframe();
    QVERIFY(window->isModified());
    window->undo();
    QVERIFY(!window->isModified());
    window->undo();
    QVERIFY(window->isModified());
    window->redo();
    QVERIFY(!window->isModified());
    window->redo();
    QVERIFY(window->isModified());

    // Opened, changed and undone: the model is as in the file
    {
      Answer answer(QMessageBox::No);
      QVERIFY(window->openFile(a));
    }
    window->clearUndoList();
    window->makeWireframe();
    window->undo();
    QVERIFY(!window->isModified());
    window->redo();
    QVERIFY(window->isModified());
  }

  // The undo limit drops the oldest steps: undoing all that are left doesn't
  // give back the model that was opened
  void undoLimitKeepsTheMark() {
    const QString a = copyModel("cube.obj", "a.obj");
    QVERIFY(window->openFile(a));
    window->clearUndoList();
    auto limit = qScopeGuard([this]() { window->setUndoLimit(20); });
    window->setUndoLimit(1);
    for ( int i = 0; i < 3; i++ ) window->makeWireframe();
    QVERIFY(window->undoSteps() < size_t(3));
    while ( window->undoSteps() > 0 ) window->undo();
    QVERIFY(faces() != 6);
    QVERIFY(window->isModified());

    // Saved there, then redone and undone as far as it goes
    QVERIFY(window->saveFile(a));
    while ( window->redoSteps() > 0 ) window->redo();
    QVERIFY(window->isModified());
    while ( window->undoSteps() > 0 ) window->undo();
    QVERIFY(!window->isModified());
  }

  void reportsAFailedSave() {
    // Closes the message box that has to appear
    bool told = false;
    QTimer timer;
    connect(&timer, &QTimer::timeout, this, [&told]() {
      if ( QWidget *box = QApplication::activeModalWidget() ) { told = true; box->close(); }
    });
    timer.start(50);
    QVERIFY(!window->saveFile(dir.filePath("missing/cube.obj")));
    QVERIFY(told);
    QVERIFY(window->isModified());
  }

  // Display > Reverse Object: the drawing follows the check mark at once
  void reversesTheObject() {
    QAction *reverse = nullptr;
    for ( QAction *action : window->findChildren<QAction*>() )
      if ( action->text().remove('&') == "Reverse Object" ) reverse = action;
    QVERIFY(reverse);
    QVERIFY(!reverse->isChecked());
    QVERIFY(!DLFLRenderer::isReversed());
    for ( bool on : { true, false } ) {
      reverse->trigger();
      QCOMPARE(reverse->isChecked(), on);
      QCOMPARE(DLFLRenderer::isReversed(), on);
      QCOMPARE(GeometryRenderer::instance()->isReversed, on);
    }
  }

  // With two actions on one shortcut, Qt runs neither ("Ambiguous shortcut")
  void noTwoActionsShareAShortcut() {
    QHash<QString, QStringList> byKey;
    for ( QAction *a : window->findChildren<QAction*>() )
      for ( const QKeySequence& key : a->shortcuts() )
        if ( !key.isEmpty() ) byKey[key.toString(QKeySequence::PortableText)] << a->text().remove('&');
    for ( QShortcut *s : window->findChildren<QShortcut*>() )
      for ( const QKeySequence& key : s->keys() )
        if ( !key.isEmpty() ) byKey[key.toString(QKeySequence::PortableText)] << "a shortcut of " + QString(s->parent()->metaObject()->className());
    QVERIFY2(byKey.size() > 50, qPrintable(QString::number(byKey.size())));
    QStringList shared;
    for ( auto it = byKey.begin(); it != byKey.end(); ++it )
      if ( it.value().size() > 1 ) shared << it.key() + ": " + it.value().join(", ");
    shared.sort();
    QVERIFY2(shared.isEmpty(), qPrintable(shared.join("\n   ")));
  }

  void unknownOptions_data() {
    QTest::addColumn<QStringList>("line");
    QTest::addColumn<QStringList>("unknown");
    const QStringList none;
    QTest::newRow("nothing") << QStringList{} << none;
    QTest::newRow("a model") << QStringList{ "a-model.obj" } << none;
    QTest::newRow("ours") << QStringList{ "--known", "--script", "--odd-name.py", "-h", "--help" } << none;
    QTest::newRow("one") << QStringList{ "--qhri", "model.obj" } << QStringList{ "--qhri" };
    QTest::newRow("two, with a value") << QStringList{ "--first=3", "--known", "-second" } << QStringList{ "--first", "-second" };
    QTest::newRow("one dash too few") << QStringList{ "-known" } << QStringList{ "-known" };
    QTest::newRow("after --") << QStringList{ "--", "--file" } << none;
    QTest::newRow("Qt") << QStringList{ "-platform", "xcb", "-style=fusion", "--style", "fusion", "-qwindowtitle", "a", "-session", "1_2" } << none;
    QTest::newRow("macOS") << QStringList{ "-psn_0_12345", "-NSDocumentRevisionsDebugMode", "YES", "-AppleLanguages", "(fr)", "-ApplePersistenceIgnoreState", "YES" } << none;
  }
  void unknownOptions() {
    QFETCH(QStringList, line);
    QFETCH(QStringList, unknown);
    QCommandLineParser parser;
    parser.addOption({ { "h", "help" }, "" });
    parser.addOption({ "script", "", "file" });
    parser.addOption({ "known", "" });
    line.prepend("topmod27");
    parser.parse(line);
    QCOMPARE(TopMod::unknownOptions(parser, line), unknown);
  }

  void keepsTheShortcutsInTheSettingsFolder() {
    // main() runs the tests in an empty folder, and test mode keeps Qt away
    // from the user's own settings folder
    const QString name = "shortcuts_en_us.xml";
    QVERIFY(!QFile::exists(QDir::current().filePath(name)));
    QVERIFY(QFile::exists(QDir(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)).filePath(name)));
  }

  // --- Models with open edges, which have a face on one side only. gui_tools
  // tries every tool on them; open_edges_tests every operation.

  // Opens a model with open edges, and closes the message that says so
  void openWithOpenEdges(const QString& name) {
    window->setModified(false);
    QVERIFY(window->openFile(name));
    QMessageBox *box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
    QVERIFY(box && box->text().startsWith("This model has open edges"));
    box->button(QMessageBox::Ok)->click();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
  }

  // Opens 2x2 squares, with 8 open edges
  void openSheet() {
    QFile file(dir.filePath("sheet.obj"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("v -1 -1 0\nv 0 -1 0\nv 1 -1 0\nv -1 0 0\nv 0 0 0\nv 1 0 0\nv -1 1 0\nv 0 1 0\nv 1 1 0\n"
               "f 1 2 5 4\nf 2 3 6 5\nf 4 5 8 7\nf 5 6 9 8\n");
    file.close();
    openWithOpenEdges(file.fileName());
    if ( QTest::currentTestFailed() ) return;
    window->clearUndoList();
    window->clearSelected();
    QCOMPARE(DLFL::countOpenEdges(window->mesh()), size_t(8));
  }

  // Selects all faces, edges and vertices, for the tools that work on them
  void selectEverything() {
    for ( auto f = window->mesh().beginFace(); f != window->mesh().endFace(); ++f ) view->setSelectedFace(*f);
    for ( auto e = window->mesh().beginEdge(); e != window->mesh().endEdge(); ++e ) view->setSelectedEdge(*e);
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) view->setSelectedVertex(*v);
  }

  // Does something that a tool must refuse: one message, and nothing changes
  void checkRefused(const std::function<void()>& use) {
    const std::string before = model();
    const size_t undo = window->undoSteps(), redo = window->redoSteps();
    for ( bool modified : { false, true } ) {
      window->showModified(modified);
      Answer answer(QMessageBox::Ok);
      use();
      QCOMPARE(answer.told, QStringList("This tool needs a closed model, and this one has open edges: 8. "
                                        "An open edge has a face on one side only."));
      QVERIFY(model() == before);
      QCOMPARE(window->undoSteps(), undo);
      QCOMPARE(window->redoSteps(), redo);
      QCOMPARE(window->isModified(), modified);
    }
    window->showModified(false);
    QVERIFY(!view->grabFramebuffer().isNull());
  }

  // Every operation that needs a closed model, by the slot that the menus,
  // toolbars and option windows call
  void refusesOpenModels_data() {
    typedef void (*Use)(Window *);
    QTest::addColumn<int>("operation");
    QTest::addColumn<void*>("use");
#define USE(name, call) { DLFL::Operation::name, [](Window *w) { call; } }
    static const struct { DLFL::Operation operation; Use use; } uses[] = {
      USE(DeleteEdge, w->setSelectionMask(MainWindow::MaskEdges); w->deleteSelected()),
      USE(DeleteEdge, w->setSelectionMask(MainWindow::MaskVertices); w->deleteSelected()),
      USE(CollapseEdge, w->collapseSelectedEdges()),
      USE(ConnectManyFaces, w->createMultiFaceHandle()),
      USE(ExtrudeOcta, w->extrusionmode = MainWindow::OctahedralExtrude; w->performExtrusion()),
      USE(Dual, w->createDual()), USE(Dual, w->subdivideRoot3()), USE(Dual, w->subdivideCubicPentagonal()),
      USE(Simplest, w->subdivideSimplest()), USE(VertexCutting, w->subdivideVertexCutting()),
      USE(DooSabin, w->subdivideDooSabin()), USE(DooSabinBC, w->subdivideDooSabinBC()),
      USE(DooSabinBCNew, w->subdivideDooSabinBCNew()), USE(Root4, w->subdivideRoot4()), USE(Sqrt3, w->subdivideSqrt3()),
      USE(Fractal, w->subdivideFractal()), USE(Stellate, w->subStellate1()), USE(DoubleStellate, w->subStellate2()),
      USE(Dome, w->subdivideDome()), USE(LoopStyle, w->subdivideLoopStyle()),
      USE(SubdivideAllFaces, w->subdivideAllFaces()), USE(SubdivideAllFaces, w->globalStellate()),
      USE(SubdivideAllFaces, w->subdivideLinearVertexInsertion()),
      USE(Crust, w->crustModeling1()), USE(Crust, w->crustModeling2()), USE(Crust, w->crustModeling3()), USE(Crust, w->crustModeling4()),
      USE(Wireframe, w->makeWireframe()), USE(Wireframe2, w->makeWireframe2()), USE(Columns, w->makeWireframeWithColumns()),
      USE(Sponge, w->createSponge()),
      USE(ConnectMidpoints, w->multiConnectMidpoints()),
      USE(CutFaces, w->setSelectionMask(MainWindow::MaskFaces); w->performCutting()),
      USE(CutEdges, w->setSelectionMask(MainWindow::MaskEdges); w->performCutting()),
      USE(CutVertices, w->setSelectionMask(MainWindow::MaskVertices); w->performCutting()),
      USE(Cleanup2gons, w->cleanup2gons()), USE(CleanupWinged, w->cleanupWingedVertices()), USE(CleanupEdges, w->edgeCleanup()),
      // With two clicks of the mouse
      USE(SpliceCorners, w->setMode(MainWindow::SpliceCorners); DLFLFaceVertexPtr c = (*w->mesh().beginFace())->front();
        w->getActive()->setSelectedFaceVertex(c); w->getActive()->setSelectedFaceVertex(c->next());
        QMouseEvent release(QEvent::MouseButtonRelease, QPointF(), QPointF(), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
        w->mouseReleaseEvent(&release); w->setMode(MainWindow::NormalMode)),
    };
#undef USE
    std::set<DLFL::Operation> tried;
    int row = 0;
    for ( const auto& u : uses ) {
      tried.insert(u.operation);
      QTest::newRow(qPrintable(QString("%1").arg(row++))) << int(u.operation) << reinterpret_cast<void*>(u.use);
    }
    for ( int i = 0; i <= int(DLFL::Operation::CleanupEdges); i++ )
      QVERIFY2(tried.count(DLFL::Operation(i)) == size_t(DLFL::needsClosedModel(DLFL::Operation(i))),
               qPrintable(QString("operation %1 is refused and not tried, or the other way round").arg(i)));
  }

  void refusesOpenModels() {
    QFETCH(void*, use);
    openSheet();
    if ( QTest::currentTestFailed() ) return;
    checkRefused([&]() { selectEverything(); reinterpret_cast<void (*)(Window *)>(use)(window); });
    window->clearSelected();
    window->setMode(MainWindow::NormalMode);
  }

  // The other ways to start a tool: a shortcut, a button of the option window
  // and the quick command line
  void refusesHoweverItStarts() {
    openSheet();
    window->setRemeshingScheme(MainWindow::Dual);
    QAction *remesh = action("Perform Remeshing");
    QVERIFY(remesh && !remesh->shortcut().isEmpty());
    checkRefused([&]() { remesh->trigger(); });
    if ( QTest::currentTestFailed() ) return;
    const QKeyCombination key = remesh->shortcut()[0];
    checkRefused([&]() {
      // Without a window manager, the window isn't active after a message box
      window->activateWindow();
      QVERIFY(QTest::qWaitForWindowActive(window));
      view->setFocus();
      QTest::keyClick(view, key.key(), key.keyboardModifiers());
      QCoreApplication::processEvents();
    });
    if ( QTest::currentTestFailed() ) { qWarning("with the shortcut"); return; }

    int row = 0;
    const QList<QAction*> listed = window->mActionListWidget->actions();
    while ( row < listed.size() && listed[row] != remesh ) row++;
    QVERIFY(row < listed.size());
    // The line takes any end of the typing for a Return, also when it loses the focus
    struct KeepFocus : QObject {
      bool eventFilter(QObject *, QEvent *e) override { return e->type() == QEvent::FocusOut; }
    } keepFocus;
    window->findChild<CommandCompleter*>()->findChild<QLineEdit*>()->installEventFilter(&keepFocus);
    checkRefused([&]() {
      QTimer typing;
      connect(&typing, &QTimer::timeout, [&]() {
        // While it opens, a key would close it before it waits for one
        if ( QThread::currentThread()->loopLevel() == 0 ) return;
        CommandCompleter *dialog = window->findChild<CommandCompleter*>();
        QLineEdit *line = dialog->findChild<QLineEdit*>();
        // It hides when another program takes the focus while it opens
        if ( !line->isVisible() ) { dialog->show(); return; }
        typing.stop();
        line->setText(remesh->toolTip());
        QTest::keyClick(line, Qt::Key_Return);
      });
      typing.start(50);
      window->getCommand();
    });
    if ( QTest::currentTestFailed() ) qWarning("with the command line");
  }

  // Each button of the option windows, also those of hidden pages. What isn't
  // refused may give a wrong model, but does no harm.
  void buttonsOnAnOpenModel() {
    int refused = 0, tried = 0;
    for ( QPushButton *button : window->mToolOptionsStackedWidget->findChildren<QPushButton*>() ) {
      openSheet();
      if ( QTest::currentTestFailed() ) return;
      selectEverything();
      const std::string before = model();
      Answer answer(QMessageBox::Ok);
      // A button may also ask for a file or a color: close that
      QTimer others;
      QObject::connect(&others, &QTimer::timeout, []() {
        QWidget *dialog = QApplication::activeModalWidget();
        if ( dialog && !qobject_cast<QMessageBox*>(dialog) ) dialog->close();
      });
      others.start(50);
      button->click();
      tried++;
      QVERIFY(!view->grabFramebuffer().isNull());
      if ( answer.told.join(' ').contains("needs a closed model") ) {
        refused++;
        QVERIFY2(model() == before && window->undoSteps() == 0 && !window->isModified(), qPrintable(button->text()));
      }
      window->undo();
      window->setMode(MainWindow::NormalMode);
    }
    QVERIFY2(tried > 20 && refused > 0, qPrintable(QString("%1 buttons, %2 refused").arg(tried).arg(refused)));
  }

  // Drawing, saving and exporting a model with open edges, before and after an
  // undo, and exporting a single face, whose triangles were quads
  void exportsOpenModels() {
    openSheet();
    window->subdivideCatmullClark(); // 24 faces instead of 16: known
    window->undo();
    QCOMPARE(DLFL::countOpenEdges(window->mesh()), size_t(8));
    QVERIFY(drawsEachWay());
    QVERIFY(window->saveFileSTL(dir.filePath("sheet.stl")));
    QCOMPARE(int(contents(dir.filePath("sheet.stl")).count("facet normal")), 16);
    window->writePatchOBJ(QFile::encodeName(dir.filePath("patches.obj")).constData());
    window->writeLG3d(QFile::encodeName(dir.filePath("sheet.m")).constData());
    QCOMPARE(counts().faces, 4);

    QFile file(dir.filePath("square.obj"));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nf 1 2 3 4\n");
    file.close();
    openWithOpenEdges(file.fileName());
    if ( QTest::currentTestFailed() ) return;
    QVERIFY(window->saveFileSTL(dir.filePath("square.stl")));
    const QByteArray stl = contents(dir.filePath("square.stl"));
    QCOMPARE(int(stl.count("facet normal")), 4);
    QCOMPARE(int(stl.count("vertex ")), 12);
  }

  // STL holds only triangles. The export writes a triangulated copy and leaves
  // the model, its undo list and its "modified" mark as they were.
  void exportsSTLWithoutChangingTheModel() {
    window->subdivideCatmullClark(); // 24 quads and one undo step
    window->setModified(true);
    const QString name = dir.filePath("cube.stl");
    QVERIFY(window->saveFileSTL(name));
    QVERIFY(window->isModified());

    QFile file(name);
    QVERIFY(file.open(QIODevice::ReadOnly));
    const QByteArray stl = file.readAll();
    const int facets = int(stl.count("facet normal"));
    QCOMPARE(facets, 4*24); // each quad as 4 triangles
    QCOMPARE(int(stl.count("vertex ")), 3*facets);

    QCOMPARE(counts().faces, 24);
    window->undo();
    QCOMPARE(counts().faces, 6);
  }

  // After opening a model with open edges, of whatever type, a box says how
  // many. It doesn't stop the program.
  void saysOpenEdges_data() {
    QTest::addColumn<QString>("name");
    for ( const char *name : { "sheet.stl", "sheet.ply", "sheet.off", "sheet.obj" } ) QTest::newRow(name) << name;
  }

  void saysOpenEdges() {
    QFETCH(QString, name);
    // 2 x 2 squares
    static const int points[9][3] = { {0,0,0}, {1,0,0}, {2,0,0}, {0,1,0}, {1,1,0}, {2,1,0}, {0,2,0}, {1,2,0}, {2,2,0} };
    static const int sides[4][4] = { {0,1,4,3}, {1,2,5,4}, {3,4,7,6}, {4,5,8,7} };
    const bool obj = name.endsWith("obj"), stl = name.endsWith("stl");
    const QString file = obj
      ? writeText(name, "v 0 0 0\nv 1 0 0\nv 2 0 0\nv 0 1 0\nv 1 1 0\nv 2 1 0\nv 0 2 0\nv 1 2 0\nv 2 2 0\nf 1 2 5 4\nf 2 3 6 5\nf 4 5 8 7\nf 5 6 9 8\n")
      : writeModel(name, points, 9, sides, 4);
    window->loadFile(file); // returns at once
    QPointer<QMessageBox> box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
    QVERIFY(box);
    QVERIFY2(box->text().contains("open edges: 8.") && box->text().contains("can't be used on such a model") && box->text().contains("wrong results") && !box->text().contains("crash"), qPrintable(box->text()));
    QVERIFY(statusBar()->currentMessage().contains("open edges (8)"));
    QCOMPARE(window->curFile, name);
    QVERIFY(!window->isModified());
    box->button(QMessageBox::Ok)->click();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(!box);
    QVERIFY(drawsEachWay());
    const QString exported = dir.filePath("exported.stl");
    QVERIFY(window->saveFileSTL(exported));
    QCOMPARE(int(contents(exported).count("facet normal")), stl ? 8 : 16);
    // The known fault that the box warns of
    window->subdivideCatmullClark();
    if ( !stl ) QCOMPARE(faces(), 24);
    window->undo();
    QVERIFY(drawsEachWay());

    // A closed model says nothing of the kind
    window->setModified(false);
    window->loadFile(writeCube("closed.ply"));
    QVERIFY(!QApplication::activeModalWidget());
    QCOMPARE(statusBar()->currentMessage(), QString("File loaded"));
  }

  // PLY and OFF keep the faces. The model, its name, its undo steps and its
  // mark stay.
  void exportsPLYAndOFF_data() {
    QTest::addColumn<QString>("suffix");
    QTest::newRow("ply") << ".ply";
    QTest::newRow("off") << ".off";
  }

  void exportsPLYAndOFF() {
    QFETCH(QString, suffix);
    QStringList menu;
    for ( const QAction *top : static_cast<QMainWindow*>(window)->menuBar()->actions() )
      if ( shown(top) == "File" )
        for ( const QAction *a : top->menu()->actions() )
          if ( a->menu() && shown(a) == "Export" )
            for ( const QAction *e : a->menu()->actions() ) menu << shown(e);
    const int stl = int(menu.indexOf("Export STL..."));
    QCOMPARE(menu.mid(stl), QStringList({ "Export STL...", "Export PLY...", "Export OFF..." }));

    window->subdivideDooSabin(); // 6 + 12 squares and 8 triangles
    const QString name = dir.filePath(QString::fromUtf8("expo\xc3\xa9") + suffix), nameBefore = window->curFile;
    for ( bool modified : { true, false } ) {
      window->setModified(modified);
      const std::string before = model();
      const size_t steps = window->undoSteps();
      QVERIFY(window->exportFile(name));
      QVERIFY(model() == before);
      QCOMPARE(window->isModified(), modified);
      QCOMPARE(window->undoSteps(), steps);
      QCOMPARE(window->curFile, nameBefore);
    }
    QVERIFY(contents(name).contains("\n4 ") && contents(name).contains("\n3 "));
    window->loadFile(name);
    QCOMPARE(faces(), 26);
    QCOMPARE(int(window->mesh().num_vertices()), 24);

    Answer answer(QMessageBox::Ok);
    QVERIFY(!window->exportFile(dir.filePath("no such folder/x" + suffix)));
    QCOMPARE(answer.told.size(), 1);
  }

  // Save asks for a name after a file of another program, and offers one with
  // .obj. The file itself is never written over.
  void savesOtherFilesUnderANewName() {
    const QString file = writeCube("import.ply");
    const QByteArray before = contents(file);
    window->loadFile(file);
    window->subdivideCatmullClark();
    QVERIFY(!window->hasOwnFile()); // which stops the auto save too

    QString offered;
    QString answer; // empty: Cancel
    QTimer timer;
    connect(&timer, &QTimer::timeout, [&]() {
      QFileDialog *d = qobject_cast<QFileDialog*>(QApplication::activeModalWidget());
      if ( !d ) return;
      offered = QFileInfo(d->selectedFiles().value(0)).fileName();
      if ( answer.isEmpty() ) { d->reject(); return; }
      d->findChild<QLineEdit*>("fileNameEdit")->setText(answer);
      static_cast<QDialog*>(d)->accept();
    });
    timer.start(50);
    QVERIFY(!window->saveFile());
    QCOMPARE(offered, QString("import.obj"));
    QVERIFY(window->isModified());
    // Even the file's own name, typed in, becomes another one
    answer = file;
    Answer replace(QMessageBox::Yes); // the dialog may ask about the name
    QVERIFY(window->saveFile());
    QCOMPARE(window->curFile, QString("import.ply.obj"));
    QCOMPARE(countsIn(dir.filePath("import.ply.obj")).faces, 24);
    QVERIFY(contents(file) == before);
    QVERIFY(window->hasOwnFile());
    // The step of the model as it was opened belongs to the new file too
    window->undo();
    QCOMPARE(faces(), 6);
    QCOMPARE(window->curFile, QString("import.ply.obj"));
  }

  // Each way of drawing, with everything switched on
  void renderers() {
    window->makeWireframe();
    QVERIFY(drawsEachWay());
    view->toggleHUD(); view->toggleFaceIDs(); view->toggleEdgeIDs(); view->toggleVertexIDs();
    QVERIFY(!view->grabFramebuffer().isNull());
    view->toggleHUD(); view->toggleFaceIDs(); view->toggleEdgeIDs(); view->toggleVertexIDs();
  }

  // ---- The curved patches, which are only made when something needs them

  void makesNoPatchesInTheUsualView() {
    window->useLightedRenderer();
    window->loadFile(TOPMOD_MODELS "/genus3hexa1.obj");
    QVERIFY(!view->grabFramebuffer().isNull());
    noPatches("after opening");
    window->createDual();
    QVERIFY(!view->grabFramebuffer().isNull());
    noPatches("after a tool");
    window->undo();
    QVERIFY(!view->grabFramebuffer().isNull());
    noPatches("after undo");
    view->setLightIntensity(1.5);
    view->setLightIntensity(GLWidget::startLightIntensity);
    noPatches("after another light");
  }

  void showsPatches() {
    PatchView patchView(window);
    window->loadFile(TOPMOD_MODELS "/genus3hexa1.obj");
    patchView.fill();
    showsThePatches("after opening in the patch view");
    window->createDual();
    showsThePatches("after a tool");
    window->undo();
    showsThePatches("after undo");
    window->redo();
    showsThePatches("after redo");
    const QImage patches = view->grabFramebuffer();
    window->useLightedRenderer();
    QVERIFY(difference(view->grabFramebuffer(), patches) > 20);
    noPatches("after leaving the patch view");
    window->undo();
    window->redo();
    window->usePatchRenderer();
    showsThePatches("after coming back");
    QVERIFY(same(view->grabFramebuffer(), patches));
    // The light can change while nothing shows them
    window->useLightedRenderer();
    view->setLightIntensity(1);
    window->usePatchRenderer();
    const QImage darker = view->grabFramebuffer();
    view->setLightIntensity(GLWidget::startLightIntensity);
    QVERIFY(difference(darker, patches) > 20);
    QVERIFY(same(view->grabFramebuffer(), patches));
  }

  // Right after the mark, the painting has to make them
  void paintingMakesThePatches() {
    PatchView patchView(window);
    patchView.fill();
    const QImage picture = view->grabFramebuffer();
    view->recomputePatches();
    noPatches("after the mark");
    view->redraw();
    QVERIFY(same(view->grabFramebuffer(), picture));
    QCOMPARE(int(view->patchobject()->list().size()), 6);
  }

  void savesPatchesWithoutShowingThem() {
    const QString without = dir.filePath("without.obj"), with = dir.filePath("with.obj");
    window->useLightedRenderer();
    window->loadFile(TOPMOD_MODELS "/genus3hexa1.obj");
    window->createDual();
    window->writePatchOBJ(QFile::encodeName(without).constData());
    noPatches("after saving");
    PatchView patchView(window);
    patchView.fill();
    const QImage picture = view->grabFramebuffer();
    window->writePatchOBJ(QFile::encodeName(with).constData());
    QVERIFY(same(view->grabFramebuffer(), picture));
    QVERIFY(!view->patchobject()->isOld());
    size_t corners = 0;
    for ( auto f = window->mesh().beginFace(); f != window->mesh().endFace(); ++f ) corners += (*f)->size();
    QCOMPARE(contents(without).count("cstype bezier"), qsizetype(corners));
    QVERIFY(contents(without) == contents(with));
  }

  // ---- Textures

  void loadsTextures_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("format"); // if it isn't that of the name
    for ( const char *name : { "a.png", "a.PNG", "a.jpg", "a.jpeg", "a.JPEG", "a.bmp", "a.ppm", "a.xpm" } )
      QTest::newRow(name) << name << QByteArray();
    QTest::newRow("a PNG named .jpg") << "b.jpg" << QByteArray("png");
    QTest::newRow("without an extension") << "picture" << QByteArray("png");
    QTest::newRow("accents") << QString::fromUtf8("\xc3\x9c""berg\xc3\xa4nge \xc3\xa9t\xc3\xa9.png") << QByteArray();
    QTest::newRow("other alphabets") << QString::fromUtf8("\xce\xb1\xce\xb2 \xe6\xbc\xa2\xe5\xad\x97 \xd0\x96.jpeg") << QByteArray();
  }
  void loadsTextures() {
    QFETCH(QString, name);
    QFETCH(QByteArray, format);
    const QColor color(200, 60, 20); // not the same with red and blue swapped
    const QString file = writePicture(name, color, format.isEmpty() ? nullptr : format.constData());
    QVERIFY2(!file.isEmpty(), "this Qt can't write the format");
    Answer ok(QMessageBox::Ok);
    QVERIFY(window->loadTexture(file));
    QVERIFY(ok.told.isEmpty());
    const QColor drawn = textured();
    QVERIFY2(sameColor(drawn, color), qPrintable(drawn.name()));
  }

  void keepsTheTextureThatCantBeReplaced_data() {
    QTest::addColumn<QString>("name");
    QTest::addColumn<QByteArray>("contents");
    QByteArray png;
    QBuffer buffer(&png);
    buffer.open(QIODevice::WriteOnly);
    QImage image(64, 64, QImage::Format_RGB32);
    image.fill(Qt::green);
    image.save(&buffer, "png");
    QTest::newRow("no picture") << "text.jpg" << QByteArray("this is no picture");
    QTest::newRow("no picture, .txt") << "text.txt" << QByteArray("this is no picture");
    QTest::newRow("empty") << "empty.png" << QByteArray("");
    QTest::newRow("cut off") << "cut.png" << png.left(40);
    QTest::newRow("damaged .bmp") << "damaged.bmp" << QByteArray("BM\x10\x00\x00\x00", 6);
    QTest::newRow("not there") << "missing.png" << QByteArray();
  }
  void keepsTheTextureThatCantBeReplaced() {
    QFETCH(QString, name);
    QFETCH(QByteArray, contents);
    const QColor before(30, 90, 210);
    QVERIFY(window->loadTexture(writePicture("before.png", before)));
    const QString file = contents.isNull() ? dir.filePath(name) : writeText(name, contents);
    QVERIFY(!file.isEmpty());
    Answer ok(QMessageBox::Ok);
    QVERIFY(!window->loadTexture(file));
    QCOMPARE(int(ok.told.size()), 1);
    QVERIFY2(ok.told[0].contains(name), qPrintable(ok.told[0]));
    const QColor drawn = textured();
    QVERIFY2(sameColor(drawn, before), qPrintable(drawn.name()));
  }

  // The dialog offers every format that Qt reads, and starts in a folder that is there
  void choosesATexture() {
    const QColor color(20, 150, 90);
    const QString file = writePicture("chosen.bmp", color);
    QStringList folders, filters;
    QTimer timer;
    connect(&timer, &QTimer::timeout, [&]() {
      if ( QFileDialog *dialog = qobject_cast<QFileDialog*>(QApplication::activeModalWidget()) ) {
        folders << dialog->directory().absolutePath();
        filters = dialog->nameFilters();
        dialog->findChild<QLineEdit*>("fileNameEdit")->setText(file);
        static_cast<QDialog*>(dialog)->accept();
      }
    });
    timer.start(50);
    window->mTextureDirectory.clear();
    action("Load Texture...")->trigger();
    QVERIFY(sameColor(textured(), color));
    action("Load Texture...")->trigger();
    timer.stop();
    QCOMPARE(int(folders.size()), 2);
    QVERIFY2(QDir(folders[0]).exists() && !folders[0].contains("$HOME"), qPrintable(folders[0]));
    QCOMPARE(folders[1], QFileInfo(file).absolutePath()); // where the last one was
    for ( const QByteArray& format : QImageReader::supportedImageFormats() )
      QVERIFY2(filters.value(0).contains("*." + format), format.constData());
  }

  // Each is one undo step, and goes into the file. Drawing alone changes nothing.
  void assignsTextureCoordinates() {
    QVERIFY(window->loadTexture(writePicture("assigned.png", Qt::red)));
    // Without the materials: an undo adds another one named default
    const auto mesh = [this]() { StringStream text, materials; window->mesh().writeDLFL(text, materials); return text.str(); };
    const std::string before = mesh();
    textured();
    QVERIFY(mesh() == before);
    QVERIFY(!window->isModified());
    QStringList names;
    QVERIFY(action("Random Tiles"));
    for ( QObject *owner : action("Random Tiles")->associatedObjects() )
      if ( const QMenu *menu = qobject_cast<QMenu*>(owner) ) {
        QCOMPARE(shown(menu->menuAction()), QString("Assign Texture Coordinates"));
        for ( const QAction *a : menu->actions() ) names << shown(a);
      }
    QCOMPARE(names, QStringList({ "Whole Picture on Each Face", "Around the Model", "Random Tiles" }));
    for ( const QString& name : names ) {
      const size_t steps = window->undoSteps();
      action(name)->trigger();
      QCOMPARE(window->undoSteps(), steps + 1);
      QVERIFY(window->isModified());
      const std::string after = mesh();
      QVERIFY(after != before);
      QVERIFY(DLFL::hasTextureCoordinates(window->mesh()));
      textured();
      QVERIFY(mesh() == after);
      const QString file = dir.filePath("assigned.obj");
      QVERIFY(window->writeFile(file, true, true));
      QVERIFY(contents(file).contains("vt 1 1") || name == "Random Tiles");
      QVERIFY(contents(file).count("vt ") == 24);
      window->undo();
      QCOMPARE(window->undoSteps(), steps);
      QVERIFY(mesh() == before);
      window->redo();
      QVERIFY(mesh() == after);
      window->undo();
    }
  }

  // The view gets the kind of OpenGL that its drawing can use, also when the core
  // profile that the new one needs isn't there
  void choosesTheDrawing() {
    const QByteArray choice = drawingChoice();
    const bool isNew = choice.isEmpty();
    view->makeCurrent();
    const QSurfaceFormat format = view->context()->format();
    qInfo("OpenGL %s, %s, %s drawing", reinterpret_cast<const char*>(glGetString(GL_VERSION)),
      format.profile() == QSurfaceFormat::CoreProfile ? "core profile" : "no core profile",
      dynamic_cast<ShaderDrawing*>(view->getDrawing()) ? "new" : "old");
    QVERIFY2((format.profile() == QSurfaceFormat::CoreProfile) == isNew,
      isNew ? "these tests need the core profile of OpenGL 3.3" : "a core profile doesn't have what the old drawing needs");
    QCOMPARE(dynamic_cast<ShaderDrawing*>(view->getDrawing()) != NULL, isNew);
    if ( !isNew ) {
      // The functions are there: a core profile gives an error for each of them
      while ( glGetError() != GL_NO_ERROR ) { }
      glMatrixMode(GL_MODELVIEW);
      glBegin(GL_TRIANGLES);
      glEnd();
      QCOMPARE(glGetError(), GLenum(GL_NO_ERROR));
    }
    // And the model is in the picture
    window->loadCube();
    for ( QColor c : { QColor(Qt::red), QColor(Qt::blue) } ) {
      QVERIFY(window->loadTexture(writePicture("drawn.png", c)));
      QVERIFY(sameColor(textured(), c));
    }
  }

  // Whatever blending QPainter left, such as that of text with colored edges
  void drawsWithItsOwnBlending() {
    const QColor color(200, 60, 20);
    QVERIFY(window->loadTexture(writePicture("blending.png", color)));
    view->makeCurrent();
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_COLOR);
    const QColor drawn = textured();
    QVERIFY2(sameColor(drawn, color), qPrintable(drawn.name()));
  }

  void makesTheTextureOnce() {
    QVERIFY(window->loadTexture(writePicture("first.png", Qt::red)));
    textured();
    view->makeCurrent();
    const GLuint name = TexturedRenderer::texture.id();
    // The new drawing keeps a texture of its own
    const bool old = view->context()->format().profile() != QSurfaceFormat::CoreProfile;
    if ( old ) QVERIFY(glIsTexture(name));
    const int before = texturesInOpenGL();
    for ( int i = 0; i < 5; i++ ) {
      window->useTexturedRenderer();
      QVERIFY(!view->grabFramebuffer().isNull());
      window->useTexturedLitRenderer();
      QVERIFY(!view->grabFramebuffer().isNull());
    }
    QCOMPARE(TexturedRenderer::texture.id(), name);
    QCOMPARE(texturesInOpenGL(), before);
    // The old one goes when another takes its place
    for ( int i = 0; i < 5; i++ ) {
      QVERIFY(window->loadTexture(writePicture("next.png", i % 2 ? Qt::red : Qt::blue)));
      QVERIFY(sameColor(textured(), i % 2 ? Qt::red : Qt::blue));
    }
    QCOMPARE(texturesInOpenGL(), before);
  }

  void helpOpensGitHub() {
    QDesktopServices::setUrlHandler("https", this, "openedUrl");
    QStringList urls;
    const QStringList items = { "Online Help", "Check for Updates", "TopMod27 on the Web",
      "Topological Mesh Modeling (Texas A&M)", "TopMod 3D by AMAXIMAL (separate project)" };
    for ( const QString& text : items ) {
      QAction *a = action(text);
      if ( a ) a->trigger();
    }
    QDesktopServices::unsetUrlHandler("https");
    for ( const QUrl& url : opened ) urls << url.toString();
    const QString home = "https://github.com/uglymike17/topmod";
    QCOMPARE(urls, QStringList({ home + "/blob/" README_REF "/README.md", home + "/releases", home,
      "https://people.tamu.edu/~ergun/research/topology/index.html", "https://github.com/AMAXIMAL/topmod3d" }));

    // In this order in the menu, the related work without a shortcut
    QStringList menu;
    for ( const QAction *top : static_cast<QMainWindow*>(window)->menuBar()->actions() )
      if ( top->menu() && shown(top) == "Help" )
        for ( const QAction *a : top->menu()->actions() ) if ( !a->isSeparator() ) menu << shown(a);
    QCOMPARE(menu.mid(menu.indexOf(items[0]), items.size()), items);
    QVERIFY(action(items[3])->shortcut().isEmpty());
    QVERIFY(action(items[4])->shortcut().isEmpty());
  }

  void aboutSaysWhatItIs() {
    // Not an Answer: on macOS the box is not modal, and trigger() returns
    // while it is open
    QString text;
    bool opensLinks = false;
    QTimer timer;
    connect(&timer, &QTimer::timeout, [&]() {
      for ( QWidget *w : QApplication::topLevelWidgets() )
        if ( QMessageBox *box = qobject_cast<QMessageBox*>(w); box && box->isVisible() ) {
          text = box->text();
          if ( QLabel *label = box->findChild<QLabel*>("qt_msgbox_label") )
            opensLinks = label->openExternalLinks() && ( label->textInteractionFlags() & Qt::LinksAccessibleByMouse );
          box->close();
        }
    });
    timer.start(50);
    action("About TopMod27")->trigger();
    QTRY_VERIFY(!text.isEmpty());
    for ( const char *part : { "<h3>TopMod27 " VER "</h3>", "Ergun Akleman, Vinod Srinivasan and Jianer Chen, Texas A&amp;M University", "version 2",
            "\"https://github.com/uglymike17/topmod\"", "See also",
            "\"https://people.tamu.edu/~ergun/research/topology/index.html\">Topological Mesh Modeling (Texas A&amp;M)</a>",
            "\"https://github.com/AMAXIMAL/topmod3d\">TopMod 3D by AMAXIMAL (separate project)</a>" } )
      QVERIFY2(text.contains(part), part);
    QVERIFY2(opensLinks, "the links don't open in the browser");
  }

  // The other languages of the menu: each has its texts, and the ones before are gone
  void languages() {
    // Not the File menu: that is File in Italian too
    const auto edit = [this]() { return static_cast<QMainWindow*>(window)->menuBar()->actions().at(1)->text().remove('&'); };
    const auto inMainWindow = [](const char *text) { return QCoreApplication::translate("MainWindow", text); };
    QStringList names;
    for ( QAction *top : static_cast<QMainWindow*>(window)->menuBar()->actions() )
      for ( QAction *item : top->menu() ? top->menu()->actions() : QList<QAction*>() )
        if ( item->menu() && item->text() == "&Language" )
          for ( QAction *entry : item->menu()->actions() ) names << entry->text();
    QCOMPARE(names, QStringList({ "English", "Spanish", "German", "French", "Italian", "Hindi" }));

    const struct { const char *name; QString edit, vertices; } languages[] = {
      { "Spanish", QString::fromUtf8("Edici\xc3\xb3n"), QString::fromUtf8("V\xc3\xa9rtices") }, { "German", "Bearbeiten", "Punkte" },
      { "Italian", "Modifica", "Vertici" },
      { "Hindi", QString::fromUtf8("\xe0\xa4\xb8\xe0\xa4\x82\xe0\xa4\xaa\xe0\xa4\xbe\xe0\xa4\xa6\xe0\xa4\xa8(E)"),
        QString::fromUtf8("\xe0\xa4\xb6\xe0\xa5\x80\xe0\xa4\xb0\xe0\xa5\x8d\xe0\xa4\xb7") } };
    for ( const auto& language : languages ) {
      // By the menu entry, from English
      QAction *entry = action(language.name);
      QVERIFY2(entry, language.name);
      entry->trigger();
      QTRY_COMPARE(edit(), language.edit);
      // No entry of the menus stays in English, except names
      for ( QAction *top : static_cast<QMainWindow*>(window)->menuBar()->actions() )
        for ( QAction *item : top->menu() ? top->menu()->actions() : QList<QAction*>() )
          for ( const char *english : { "Export", "Select Multiple", "Select Similar", "Select Edges from Faces",
                  "Select Vertices from Edges", "Tool Options - Insert Edge", "TopMod27 Animated Help" } )
            QVERIFY2(item->text().remove('&') != english, english);
      QCOMPARE(inMainWindow("Vertices"), language.vertices);
      // lupdate doesn't find this one
      for ( const char *text : { DLFL::needsClosedModelText, DLFL::noColumnsText, DLFL::noHullText, DLFL::noConnectionText } )
        QVERIFY2(inMainWindow(text) != text, language.name);
      QVERIFY2(inMainWindow(DLFL::needsClosedModelText).contains("%1"), language.name);
      // The script editor puts these around a file name
      QCOMPARE(QCoreApplication::translate("DLFLScriptEditor", "load(\""), QString("load(\""));
      window->setLanguageEnglish();
      QTRY_COMPARE(edit(), QString("Edit"));
      QCOMPARE(inMainWindow("Vertices"), QString("Vertices"));
    }
    // From one to the other: nothing stays of the one before
    window->setLanguageHindi();
    window->setLanguageGerman();
    QTRY_COMPARE(edit(), QString("Bearbeiten"));
    window->setLanguageEnglish();
    QTRY_COMPARE(edit(), QString("Edit"));
    QCOMPARE(inMainWindow("Vertices"), QString("Vertices"));
  }

  void french() {
    window->setLanguageFrench();
    window->retranslateUi();
    QCOMPARE(static_cast<QMainWindow*>(window)->menuBar()->actions().first()->text().remove('&'), QString("Fichier"));
    QVERIFY(action(QString::fromUtf8("Mod\xc3\xa9lisation topologique de maillages (Texas A&M)")));
    QVERIFY(action("TopMod 3D par AMAXIMAL (projet distinct)"));
    // The texts of the About window
    const QString about = QCoreApplication::translate("MainWindow", "<h3>TopMod27 %1</h3>"
      "<p>Topological mesh modeler</p>"
      "<p>Original TopMod by Ergun Akleman, Vinod Srinivasan and Jianer Chen, Texas A&amp;M University.</p>"
      "<p>Free software under the GNU General Public License, version 2.</p>");
    QVERIFY2(about.contains("TopMod original par Ergun Akleman"), qPrintable(about));
    QCOMPARE(QCoreApplication::translate("MainWindow", "See also"), QString("Voir aussi"));
    QVERIFY(QCoreApplication::translate("MainWindow", DLFL::needsClosedModelText).startsWith("Cet outil"));
    QVERIFY(QCoreApplication::translate("MainWindow", DLFL::noColumnsText).startsWith("Impossible de"));
    // The Mode page of the Preferences
    const auto preferences = [](const char *text) { return QCoreApplication::translate("TopModPreferences", text); };
    QCOMPARE(preferences("Default (follows the system)"), QString::fromUtf8("Par d\xc3\xa9" "faut (suit le syst\xc3\xa8me)"));
    QCOMPARE(preferences("Light"), QString("Clair"));
    QCOMPARE(preferences("Dark"), QString("Sombre"));
    window->setLanguageEnglish();
    window->retranslateUi();
    QCOMPARE(static_cast<QMainWindow*>(window)->menuBar()->actions().first()->text().remove('&'), QString("File"));
  }
};

int main(int argc, char **argv) {
#ifdef _MSC_VER
  // Report a failed runtime check as text instead of in a message box
  _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
  // As in main.cc of the program
  wantDrawing();
#ifdef Q_OS_WIN
  QCoreApplication::setAttribute(Qt::AA_UseDesktopOpenGL);
#endif
  // Leave the user's own settings alone
  QTemporaryDir settings;
  QSettings::setDefaultFormat(QSettings::IniFormat);
  QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, settings.path());
  // Dialogs that a test can answer
  QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
  const QString start = QDir::currentPath();
  QTemporaryDir work;
  QDir::setCurrent(work.path());
  QApplication app(argc, argv);
  settleDrawing();
  GuiTests tests;
  const int result = QTest::qExec(&tests, argc, argv);
  QDir::setCurrent(start);
  return result;
}

#include "gui_tests.moc"
