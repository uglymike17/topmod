// Compares two ways of drawing the view and of picking with the mouse, in the
// same program on the same computer: the present one, and the one that is to
// take its place. Until that is there, the present one is compared with itself.
//
// draws      two pictures of the same scene
// picks      what is found at a grid of points
// clicks     what real clicks select, in the window
// drags      what a rectangle selects, in the window
// times      how long drawing one picture takes; it only fails if nothing is drawn
//
// The pictures that differ are kept in the folder that TOPMOD_PICTURES names, if
// it is set. With TOPMOD_ALL_PICTURES=1, all are.

#include <QtTest>
#include <QtWidgets>
#include <QSurfaceFormat>

#include <algorithm>
#include <cmath>
#include <functional>

#include "FixedDrawing.hh"
#include "MainWindow.hh"

#ifdef _MSC_VER
#include <crtdbg.h>
#endif

class DrawingTests;

namespace {

// Reaches what MainWindow and GLWidget keep to themselves
class Window : public MainWindow {
  friend class ::DrawingTests;
public:
  DLFLObject& mesh() { return object; }
  void setTexture(const QString& file) {
    const QByteArray name = QFile::encodeName(file);
    textured->setTexture(name.constData());
    texturedlit->setTexture(name.constData());
  }
};
struct View : GLWidget {
  static constexpr auto camera = &View::mCamera;
  static constexpr auto faceIDs = &View::mShowFaceIDs;
  static constexpr auto edgeIDs = &View::mShowEdgeIDs;
  static constexpr auto vertexIDs = &View::mShowVertexIDs;
  static constexpr auto selectedIDs = &View::mShowSelectedIDs;
  static constexpr auto hud = &View::mShowHUD;
  static constexpr auto axes = &View::showaxes;
};

// ---- Comparing pictures

// How far two pictures may be apart
const int rounding = 4;             // in a color, of 255
const double strayPixels = 0.0001;  // the part of the picture that may be wrong all the same
const int boxSize = 8;              // see Difference::boxes
const double boxTolerance = 3;      // in the mean color of a box

struct Difference {
  // Pixels with a color that the other picture doesn't have there, nor between
  // the colors of the pixels around it, give or take half of how much these
  // differ. An edge that is smoothed in another way or lies up to a pixel further
  // is not wrong; a flat color that differs is, as nothing differs around it.
  int pixels = 0;
  // Boxes whose mean color differs, wherever within a pixel they are laid. This
  // sees what the pixels don't: a line that is wider, or fainter.
  int boxes = 0;
  int worstPixel = 0;    // how far outside, in a color
  double worstBox = 0;
  QRect where;           // around all of them
  bool sameSize = true;
  int allowed = 0;       // pixels

  bool tooMuch() const { return !sameSize || pixels > allowed || boxes > 0; }
  QString text() const {
    if ( !sameSize ) return "the pictures have different sizes";
    return QString("%1 wrong pixels (%2 allowed), by up to %3 of 255; %4 boxes with another mean color, by up to %5; "
                   "in the rectangle from %6, %7 to %8, %9")
      .arg(pixels).arg(allowed).arg(worstPixel).arg(boxes).arg(worstBox, 0, 'f', 1)
      .arg(where.left()).arg(where.top()).arg(where.right()).arg(where.bottom());
  }
};

// One color of a picture
struct Channel {
  int w, h;
  std::vector<int> v;
  Channel(const QImage& image, int shift) : w(image.width()), h(image.height()), v(size_t(w)*h) {
    for ( int y = 0; y < h; y++ ) {
      const QRgb *line = reinterpret_cast<const QRgb*>(image.constScanLine(y));
      for ( int x = 0; x < w; x++ ) v[size_t(y)*w + x] = (line[x] >> shift) & 0xff;
    }
  }
  // The lowest or highest value of each pixel and the 8 around it
  template <class Best> std::vector<int> around(Best best) const {
    std::vector<int> rows(v.size()), all(v.size());
    for ( int y = 0; y < h; y++ )
      for ( int x = 0; x < w; x++ ) {
        const int *p = &v[size_t(y)*w];
        rows[size_t(y)*w + x] = best(p[x], best(p[qMax(x - 1, 0)], p[qMin(x + 1, w - 1)]));
      }
    for ( int y = 0; y < h; y++ ) {
      const int *up = &rows[size_t(qMax(y - 1, 0))*w], *p = &rows[size_t(y)*w], *down = &rows[size_t(qMin(y + 1, h - 1))*w];
      for ( int x = 0; x < w; x++ ) all[size_t(y)*w + x] = best(p[x], best(up[x], down[x]));
    }
    return all;
  }
  // The sum of all pixels above and to the left of a point
  std::vector<int> sums() const {
    std::vector<int> s(size_t(w + 1)*(h + 1));
    for ( int y = 0; y < h; y++ )
      for ( int x = 0, row = 0; x < w; x++ ) {
        row += v[size_t(y)*w + x];
        s[size_t(y + 1)*(w + 1) + x + 1] = s[size_t(y)*(w + 1) + x + 1] + row;
      }
    return s;
  }
};

Difference comparePictures(const QImage& a, const QImage& b) {
  Difference d;
  if ( a.size() != b.size() || a.isNull() ) { d.sameSize = false; return d; }
  const int w = a.width(), h = a.height();
  d.allowed = int(strayPixels*w*h);
  if ( a == b ) return d;
  std::vector<int> pixels(size_t(w)*h);
  std::vector<double> boxes(size_t(w/boxSize)*(h/boxSize));
  const auto low = [](int p, int q) { return qMin(p, q); };
  const auto high = [](int p, int q) { return qMax(p, q); };
  for ( int shift : { 16, 8, 0 } ) {
    const Channel channels[2] = { Channel(a, shift), Channel(b, shift) };
    const std::vector<int> sums[2] = { channels[0].sums(), channels[1].sums() };
    const std::vector<int> lows[2] = { channels[0].around(low), channels[1].around(low) };
    const std::vector<int> highs[2] = { channels[0].around(high), channels[1].around(high) };
    for ( int i = 0; i < 2; i++ ) { // each picture in the other one
      const std::vector<int>& mine = channels[i].v;
      const std::vector<int>& lowest = lows[1 - i], & highest = highs[1 - i];
      for ( size_t p = 0; p < mine.size(); p++ ) {
        const int slack = qMax(highs[0][p] - lows[0][p], highs[1][p] - lows[1][p])/2;
        pixels[p] = qMax(pixels[p], qMax(lowest[p] - mine[p], mine[p] - highest[p]) - slack);
      }

      const auto mean = [&](const std::vector<int>& s, int x, int y) {
        const size_t top = size_t(y)*(w + 1) + x, bottom = size_t(y + boxSize)*(w + 1) + x;
        return double(s[bottom + boxSize] - s[bottom] - s[top + boxSize] + s[top])/(boxSize*boxSize);
      };
      for ( int by = 0; by < h/boxSize; by++ )
        for ( int bx = 0; bx < w/boxSize; bx++ ) {
          const int x = bx*boxSize, y = by*boxSize;
          double least = 1000, most = 0;
          for ( int dy = -1; dy <= 1; dy++ )
            for ( int dx = -1; dx <= 1; dx++ ) {
              if ( x + dx < 0 || y + dy < 0 || x + dx + boxSize > w || y + dy + boxSize > h ) continue;
              const double m = mean(sums[1 - i], x + dx, y + dy);
              least = qMin(least, m); most = qMax(most, m);
            }
          const double m = mean(sums[i], x, y);
          double& box = boxes[size_t(by)*(w/boxSize) + bx];
          box = qMax(box, qMax(least - m, m - most));
        }
    }
  }
  for ( int y = 0; y < h; y++ )
    for ( int x = 0; x < w; x++ ) {
      const int p = pixels[size_t(y)*w + x];
      d.worstPixel = qMax(d.worstPixel, p);
      if ( p > rounding ) { d.pixels++; d.where |= QRect(x, y, 1, 1); }
    }
  for ( int by = 0; by < h/boxSize; by++ )
    for ( int bx = 0; bx < w/boxSize; bx++ ) {
      const double m = boxes[size_t(by)*(w/boxSize) + bx];
      d.worstBox = qMax(d.worstBox, m);
      if ( m > boxTolerance ) { d.boxes++; d.where |= QRect(bx*boxSize, by*boxSize, boxSize, boxSize); }
    }
  return d;
}

// The first picture, the second, and in black where they aren't the same
QImage besides(const QImage& a, const QImage& b) {
  QImage all(a.width() + b.width() + a.width(), qMax(a.height(), b.height()), QImage::Format_RGB32);
  all.fill(Qt::white);
  QPainter p(&all);
  p.drawImage(0, 0, a);
  p.drawImage(a.width(), 0, b);
  p.end();
  for ( int y = 0; y < qMin(a.height(), b.height()); y++ )
    for ( int x = 0; x < qMin(a.width(), b.width()); x++ )
      if ( (a.pixel(x, y) ^ b.pixel(x, y)) & 0xffffff ) all.setPixel(a.width() + b.width() + x, y, qRgb(0, 0, 0));
  return all;
}

// ---- Models

const QStringList models = { "cube", "holes", "concave", "colored", "generated" };

// A star of 5 points and an L, each as a plate: their fronts and backs are faces
// with corners that point inwards
QByteArray concaveModel() {
  QList<QList<QPointF>> shapes(2);
  for ( int i = 0; i < 10; i++ ) {
    const double r = i % 2 ? 0.8 : 2, angle = i*M_PI/5;
    shapes[0] << QPointF(r*std::sin(angle) - 2, r*std::cos(angle));
  }
  shapes[1] = { { 0.5, -1.5 }, { 3.5, -1.5 }, { 3.5, -0.5 }, { 1.5, -0.5 }, { 1.5, 2 }, { 0.5, 2 } };
  // Counterclockwise from the front
  std::reverse(shapes[0].begin(), shapes[0].end());
  QByteArray points, faces;
  int first = 1;
  for ( const QList<QPointF>& shape : shapes ) {
    const int n = int(shape.size());
    QByteArray front = "f", back = "f";
    for ( double z : { 0.5, -0.5 } )
      for ( const QPointF& p : shape ) points += QString("v %1 %2 %3\n").arg(p.x()).arg(p.y()).arg(z).toLatin1();
    for ( int i = 0; i < n; i++ ) {
      const int next = (i + 1) % n;
      front += ' ' + QByteArray::number(first + i);
      back += ' ' + QByteArray::number(first + n + n - 1 - i);
      faces += QString("f %1 %2 %3 %4\n").arg(first + i).arg(first + n + i).arg(first + n + next).arg(first + next).toLatin1();
    }
    faces += front + '\n' + back + '\n';
    first += 2*n;
  }
  return points + faces;
}

// A torus of n by m quads, with a place in the texture for every corner
QByteArray torus(int n, int m) {
  QByteArray text;
  text.reserve(n*m*70);
  for ( int i = 0; i < n; i++ )
    for ( int k = 0; k < m; k++ ) {
      const double u = 2*M_PI*i/n, v = 2*M_PI*k/m, r = 3 + 1.2*std::cos(v);
      text += QByteArray("v ") + QByteArray::number(r*std::cos(u)) + ' ' + QByteArray::number(1.2*std::sin(v)) + ' '
        + QByteArray::number(-r*std::sin(u)) + '\n';
    }
  for ( int i = 0; i <= n; i++ )
    for ( int k = 0; k <= m; k++ )
      text += "vt " + QByteArray::number(4.0*i/n) + ' ' + QByteArray::number(2.0*k/m) + '\n';
  for ( int i = 0; i < n; i++ )
    for ( int k = 0; k < m; k++ ) {
      text += 'f';
      const int corners[4][2] = { { i, k }, { i + 1, k }, { i + 1, k + 1 }, { i, k + 1 } };
      for ( const auto& c : corners )
        text += ' ' + QByteArray::number((c[0] % n)*m + c[1] % m + 1) + '/' + QByteArray::number(c[0]*(m + 1) + c[1] + 1);
      text += '\n';
    }
  return text;
}

// A picture that isn't the same upside down, mirrored, or with red and blue swapped.
// Its frame has one color: a model without places in the texture has its corner
// everywhere, where rounding decides between the first pixel and the last.
QImage texture() {
  QImage image(64, 64, QImage::Format_RGB32);
  for ( int y = 0; y < 64; y++ )
    for ( int x = 0; x < 64; x++ )
      image.setPixel(x, y, qMin(x, y) < 2 || qMax(x, y) > 61 ? qRgb(200, 90, 150) : (x/8 + y/8) % 2 ? qRgb(4*x, 4*y, 60) : x < 32 ? qRgb(230, 200, 40) : qRgb(40, 160, 220));
  return image;
}

const char *const rendererSlots[7][2] = {
  { "wireframe", "useWireframeRenderer" }, { "normal", "useNormalRenderer" }, { "lighted", "useLightedRenderer" },
  { "textured", "useTexturedRenderer" }, { "textured lighted", "useTexturedLitRenderer" },
  { "patch", "usePatchRenderer" }, { "colorable", "useColorableRenderer" } };

// Measures the drawing of the scene until the graphics card is done with it
class Timed : public ViewDrawing {
  ViewDrawing& d;
  static void finish() { glFinish(); }
public:
  std::vector<double> milliseconds;
  explicit Timed(ViewDrawing& drawing) : d(drawing) {}
  void initialize(const ViewScene& s) override { d.initialize(s); }
  void draw(const ViewScene& s) override {
    finish();
    QElapsedTimer timer;
    timer.start();
    d.draw(s);
    finish();
    milliseconds.push_back(timer.nsecsElapsed()/1e6);
  }
  void drawAxisIndicator(const ViewScene& s) override { d.drawAxisIndicator(s); }
  std::vector<PickHit<DLFLVertexPtr>> pickVertices(const ViewScene& s, const PickArea& a) override { return d.pickVertices(s, a); }
  std::vector<PickHit<DLFLEdgePtr>> pickEdges(const ViewScene& s, const PickArea& a) override { return d.pickEdges(s, a); }
  std::vector<PickHit<DLFLFacePtr>> pickFaces(const ViewScene& s, const PickArea& a, bool front) override { return d.pickFaces(s, a, front); }
  std::vector<PickHit<DLFLFaceVertexPtr>> pickCorners(const ViewScene& s, const PickArea& a, DLFLFacePtr f) override { return d.pickCorners(s, a, f); }
  std::vector<PickHit<int>> pickAxes(const ViewScene& s, const PickArea& a) override { return d.pickAxes(s, a); }
};

}

class DrawingTests : public QObject {
  Q_OBJECT

  Window *window;
  GLWidget *view;
  QTemporaryDir dir;
  QString pictures, loaded;
  QHash<QString, QImage> plainPictures;

  // The two that are compared. The new drawing goes in place of the second.
  FixedDrawing present, other;

  // ---- The scene

  template <class List> static typename List::value_type nth(List list, int n) {
    auto it = list.begin();
    std::advance(it, n % int(list.size()));
    return *it;
  }

  void open(const QString& name, const QByteArray& text) {
    QFile file(dir.filePath(name));
    QVERIFY(file.open(QIODevice::WriteOnly) && file.write(text) == text.size());
    file.close();
    window->setModified(false);
    window->loadFile(file.fileName());
  }

  // The IDs of the elements depend on what was open before: only the same
  // loaded model is compared
  void load(const QString& model) {
    view->clearSelected();
    if ( loaded == model ) return;
    loaded = model;
    window->setModified(false);
    if ( model == "cube" ) window->loadCube();
    else if ( model == "concave" ) open("concave.obj", concaveModel());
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

  PerspCamera& camera() { return *(view->*View::camera); }

  // The whole model, from this direction
  void lookFrom(const Vector3d& eye, const Vector3d& up = Vector3d(0, 1, 0)) {
    camera() = PerspCamera(eye, Vector3d(0, 0, 0), up);
    std::vector<Vector3d> points;
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) points.push_back((*v)->coords);
    view->frame(points);
  }

  void useRenderer(int i) { QVERIFY(QMetaObject::invokeMethod(window, rendererSlots[i][1], Qt::DirectConnection)); }

  // As the program starts, with this model
  void plain(const QString& model) {
    GeometryRenderer *gr = GeometryRenderer::instance();
    gr->drawWireframe = true;
    gr->drawSilhouette = gr->drawVertices = gr->drawFaceCentroids = gr->drawFaceNormals = false;
    if ( DLFLRenderer::isReversed() ) view->toggleObjectOrientation();
    if ( gr->antialiasing ) view->toggleAntialiasing();
    for ( auto flag : { View::faceIDs, View::edgeIDs, View::vertexIDs, View::selectedIDs, View::hud, View::axes } ) view->*flag = false;
    view->setRenderingEnabled(true);
    view->setViewportColor(Qt::white);
    view->setWireframeThickness(1);
    window->setMode(MainWindow::NormalMode);
    window->mesh().tr.reset();
    load(model);
    lookFrom(Vector3d(10, 10, 10));
    useRenderer(2);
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

  // What can be shown on top of a model, or in another way
  struct Extra { const char *name; std::function<void()> show; };
  const QList<Extra> extras = {
    { "without edges", []() { GeometryRenderer::instance()->drawWireframe = false; } },
    { "vertices", []() { GeometryRenderer::instance()->drawVertices = true; } },
    { "normals", []() { GeometryRenderer::instance()->drawFaceNormals = true; } },
    { "silhouette", []() { GeometryRenderer::instance()->drawSilhouette = true; } },
    { "middles of faces", []() { GeometryRenderer::instance()->drawFaceCentroids = true; } },
    { "IDs", [this]() { view->*View::faceIDs = view->*View::edgeIDs = view->*View::vertexIDs = true; } },
    { "selected", [this]() { select(true, true, true, true); } },
  };
  const QList<Extra> once = {
    { "selected vertices", [this]() { select(true, false, false, false); } },
    { "selected edges", [this]() { select(false, true, false, false); } },
    { "selected faces", [this]() { select(false, false, true, false); } },
    { "selected corners", [this]() { select(false, false, false, true); } },
    { "IDs of what is selected", [this]() { select(true, true, true, true); view->*View::selectedIDs = true; } },
    { "face IDs", [this]() { view->*View::faceIDs = true; } },
    { "edge IDs", [this]() { view->*View::edgeIDs = true; } },
    { "vertex IDs", [this]() { view->*View::vertexIDs = true; } },
    { "long axes", [this]() { view->*View::axes = true; } },
    { "numbers of the model", [this]() { view->*View::hud = true; } },
    { "smooth lines", [this]() { view->toggleAntialiasing(); } },
    { "wide lines", [this]() { view->setWireframeThickness(3); } },
    { "inside out", [this]() { view->toggleObjectOrientation(); } },
    { "another background", [this]() { view->setViewportColor(QColor(90, 100, 140)); } },
    { "moved and stretched", [this]() {
        auto& m = window->mesh().tr.transform;
        m[0][3] = 0.3; m[1][3] = -0.4; m[0][0] = 1.3; m[2][2] = 0.6; } },
    { "a vertex that is moved", [this]() {
        view->getLocatorPtr()->setActiveVertex(nth(window->mesh().getVertexList(), 0));
        view->getLocatorPtr()->setSelectedAxis(1);
        view->addToSelection(view->getLocatorPtr()); } },
    { "without the model", [this]() { view->setRenderingEnabled(false); } },
  };
  // The program has one kind of view, perspective, which the mouse turns
  const QList<Extra> directions = {
    { "from the front", [this]() { lookFrom(Vector3d(0, 0, 10)); } },
    { "from the back", [this]() { lookFrom(Vector3d(0, 0, -10)); } },
    { "from the right", [this]() { lookFrom(Vector3d(10, 0, 0)); } },
    { "from the left", [this]() { lookFrom(Vector3d(-10, 0, 0)); } },
    { "from the top", [this]() { lookFrom(Vector3d(0, 10, 0), Vector3d(0, 0, -1)); } },
    { "from the bottom", [this]() { lookFrom(Vector3d(0, -10, 0), Vector3d(0, 0, 1)); } },
    { "from below, tilted", [this]() { lookFrom(Vector3d(-7, -5, 6), Vector3d(0.4, 1, 0)); } },
    { "from far away", [this]() { camera() = PerspCamera(Vector3d(40, 25, 30), Vector3d(0, 0, 0), Vector3d(0, 1, 0)); } },
    { "from nearby", [this]() {
        const Vector3d middle = camera().getCenter(), eye = camera().getEye();
        camera() = PerspCamera(middle + 0.45*(eye - middle), middle, Vector3d(0, 1, 0)); } },
    { "with a wide angle", [this]() { camera().setFOV(110); } },
  };

  // ---- Both drawings

  // The second picture of each: the first one can still have the settings of
  // OpenGL that the other drawing left
  QImage picture(ViewDrawing& drawing) {
    view->setDrawing(&drawing);
    // The textured renderers don't set the blending: they take what QPainter
    // left, which depends on what was painted before. Here it is as at the start.
    view->makeCurrent();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return view->grabFramebuffer().convertToFormat(QImage::Format_RGB32);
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
    QString name = QString("drawing-%1-%2.png").arg(QTest::currentDataTag()).arg(view->devicePixelRatioF()*100);
    name.replace(QRegularExpression("[ ,:/]+"), "-");
    const QString file = QDir(pictures).filePath(name);
    if ( besides(a, b).save(file) ) qInfo("Both pictures, and where they differ: %s", qPrintable(file));
  }

  // Calls look() with the one drawing and then with the other
  template <class T> std::pair<T, T> both(const std::function<T()>& look) {
    view->setDrawing(&present);
    T first = look();
    view->setDrawing(&other);
    T second = look();
    view->setDrawing(NULL);
    return { first, second };
  }

  // Lines that are not the same, the first few in full
  static QString differences(const QStringList& a, const QStringList& b) {
    if ( a.size() != b.size() ) return QString("%1 results and %2").arg(a.size()).arg(b.size());
    QStringList wrong;
    for ( int i = 0; i < a.size(); i++ ) if ( a[i] != b[i] ) wrong << a[i] + "  |  " + b[i];
    if ( wrong.isEmpty() ) return QString();
    return QString("%1 of %2 differ:\n").arg(wrong.size()).arg(a.size()) + wrong.mid(0, 8).join('\n');
  }

  template <class T> static QString id(T *item) { return item ? QString::number(item->getID()) : QString("-"); }
  static QString id(DLFLFaceVertexPtr corner) {
    return corner ? QString("%1 of face %2").arg(corner->vertex->getID()).arg(corner->getFacePtr()->getID()) : QString("-");
  }
  template <class T> static QString ids(const std::vector<T*>& items) {
    QStringList all;
    for ( T *item : items ) all << id(item);
    return all.isEmpty() ? QString("-") : all.join(' ');
  }

  QString selection() {
    return QString("vertices %1, edges %2, faces %3, corners %4").arg(ids(view->getSelectedVertices()), ids(view->getSelectedEdges()),
      ids(view->getSelectedFaces()), ids(view->getSelectedCorners()));
  }

  // A grid over the model and a bit around it, with y downwards
  QList<QPoint> grid(int columns, int rows) {
    GLdouble model[16], proj[16], x, y, z; GLint area[4];
    view->getView(model, proj, area);
    QPolygonF all;
    for ( auto v = window->mesh().beginVertex(); v != window->mesh().endVertex(); ++v ) {
      const Vector3d p = (*v)->coords;
      if ( gluProject(p[0], p[1], p[2], model, proj, area, &x, &y, &z) == GL_TRUE ) all << QPointF(x, view->height() - y);
    }
    const QRect r = all.boundingRect().toAlignedRect().adjusted(-15, -15, 15, 15) & view->rect();
    QList<QPoint> points;
    for ( int row = 0; row < rows; row++ )
      for ( int c = 0; c < columns; c++ )
        points << QPoint(r.x() + (2*c + 1)*r.width()/(2*columns), r.y() + (2*row + 1)*r.height()/(2*rows));
    return points;
  }

  // A point just inside each corner of each face, also of those behind: a grid
  // can miss a corner, which depends on the height that the window leaves the view
  QList<QPoint> insideCorners() {
    GLdouble model[16], proj[16], x, y, z; GLint area[4];
    view->getView(model, proj, area);
    QList<QPoint> points;
    for ( auto f = window->mesh().beginFace(); f != window->mesh().endFace(); ++f ) {
      const Vector3d center = (*f)->geomCentroid();
      DLFLFaceVertexPtrArray corners;
      (*f)->getCorners(corners);
      for ( DLFLFaceVertexPtr corner : corners ) {
        const Vector3d p = corner->getVertexCoords()*0.97 + center*0.03;
        if ( gluProject(p[0], p[1], p[2], model, proj, area, &x, &y, &z) == GL_TRUE ) points << QPoint(qRound(x), qRound(view->height() - y));
      }
    }
    return points;
  }

  void drag(QPoint from, QPoint to) {
    QTest::mousePress(view, Qt::LeftButton, Qt::NoModifier, from);
    // QTest::mouseMove has no buttons
    for ( QPoint p : { (from + to)/2, to } ) {
      QMouseEvent move(QEvent::MouseMove, p, view->mapToGlobal(p), Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
      QApplication::sendEvent(view, &move);
    }
    QTest::mouseRelease(view, Qt::LeftButton, Qt::NoModifier, to);
  }

  static void addModels() {
    QTest::addColumn<QString>("model");
    for ( const QString& model : models ) QTest::newRow(qPrintable(model)) << model;
  }

private slots:
  void initTestCase() {
    QTest::failOnWarning(QRegularExpression("QObject::connect"));
    QVERIFY(dir.isValid());
    pictures = qEnvironmentVariable("TOPMOD_PICTURES");
    if ( !pictures.isEmpty() ) QVERIFY(QDir().mkpath(pictures));
    window = new Window;
    view = window->getActive();
    window->resize(760, 640);
    window->show();
    QVERIFY(QTest::qWaitForWindowExposed(window));
    QVERIFY(view->isValid());
    window->mToolOptionsDockWidget->hide();
    QVERIFY(texture().save(dir.filePath("texture.png")));
    window->setTexture(dir.filePath("texture.png"));
    view->makeCurrent();
    qInfo("scale factor %g, view of %d by %d, %s, OpenGL %s", view->devicePixelRatioF(), view->width(), view->height(),
      reinterpret_cast<const char*>(glGetString(GL_RENDERER)), reinterpret_cast<const char*>(glGetString(GL_VERSION)));
  }
  void cleanupTestCase() {
    if ( window && view ) view->setDrawing(NULL);
    window->setModified(false);
    delete window;
  }

  // The comparison itself: it must see what is wrong, and leave alone what isn't
  void comparison() {
    const auto draw = [](QColor face, double width, double shift) {
      QImage image(320, 240, QImage::Format_RGB32);
      image.fill(Qt::white);
      QPainter p(&image);
      p.setRenderHint(QPainter::Antialiasing);
      p.translate(shift, 0);
      p.setPen(QPen(Qt::black, width));
      p.setBrush(face);
      p.drawPolygon(QPolygonF({ { 40, 30 }, { 280, 60 }, { 250, 200 }, { 70, 180 } }));
      return image;
    };
    const QColor orange(230, 140, 40);
    const QImage image = draw(orange, 1, 0);
    QVERIFY(!comparePictures(image, image).tooMuch());
    QVERIFY(!comparePictures(image, draw(QColor(232, 139, 41), 1, 0)).tooMuch()); // rounding
    QVERIFY(!comparePictures(image, draw(orange, 1, 0.4)).tooMuch());
    QVERIFY(comparePictures(image, draw(QColor(240, 140, 40), 1, 0)).pixels > 1000);
    QVERIFY(comparePictures(image, draw(orange, 1.5, 0)).boxes > 10);
    QVERIFY(comparePictures(image, draw(orange, 1, 4)).tooMuch());
    QVERIFY(comparePictures(image, QImage(10, 10, QImage::Format_RGB32)).tooMuch());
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
      // Each renderer with everything on the cube, the usual one on the others
      for ( int r = 0; r < 7; r++ )
        if ( model == "cube" || r == 2 )
          for ( const Extra& e : std::as_const(extras) ) row(model, r, e.name);
      if ( model == "cube" || model == "colored" ) for ( const Extra& e : std::as_const(directions) ) row(model, 2, e.name);
    }
    for ( const Extra& e : std::as_const(once) ) row("colored", 2, e.name);
  }
  void draws() {
    QFETCH(QString, model);
    QFETCH(int, renderer);
    QFETCH(QString, extra);
    plain(model);
    useRenderer(renderer);
    const QString key = model + rendererSlots[renderer][0];
    if ( extra.isEmpty() ) plainPictures[key] = picture(present);
    else {
      if ( !plainPictures.contains(key) ) plainPictures[key] = picture(present); // when only this row runs
      for ( const Extra& e : extras + once + directions ) if ( extra == e.name ) e.show();
    }

    const QImage a = picture(present), b = picture(other);
    view->setDrawing(NULL);
    // The scene is what it says: something is drawn, and not the same as without
    // the extra. The small axes are always there. Lines are smooth already where
    // OpenGL takes several samples for each pixel.
    const bool empty = extra == "without the model" || (extra == "without edges" && renderer == 0);
    const int drawn = otherColors(a), few = a.width()*a.height()/1000;
    QVERIFY2(empty ? drawn < few : drawn > few, qPrintable(QString("%1 pixels are drawn").arg(drawn)));
    if ( !extra.isEmpty() && extra != "smooth lines" ) QVERIFY2(a != plainPictures[key], "this looks the same without it");

    const Difference d = comparePictures(a, b);
    if ( d.tooMuch() || qEnvironmentVariableIntValue("TOPMOD_ALL_PICTURES") ) keep(a, b);
    QVERIFY2(!d.tooMuch(), qPrintable(d.text()));
  }

  void picks_data() { addModels(); }
  void picks() {
    QFETCH(QString, model);
    plain(model);
    QSet<QString> found[5];
    int nothing = 0;
    const QList<QPoint> points = grid(26, 20) + (model == "cube" ? insideCorners() : QList<QPoint>());
    const auto results = both<QStringList>([&]() {
      QStringList list;
      for ( QPoint p : points ) {
        const int x = p.x(), y = view->height() - p.y();
        const DLFLFacePtr face = view->selectFace(x, y);
        const QString is[5] = { id(face), id(view->selectEdge(x, y)), id(view->selectVertex(x, y)),
          face ? id(view->selectFaceVertex(face, x, y)) : QString("-"), id(view->deselectFaces(x, y)) };
        for ( int i = 0; i < 5; i++ ) if ( is[i] != "-" ) found[i].insert(is[i]);
        if ( !face ) nothing++;
        // Small areas with everything in them, also what is hidden
        list << QString("at %1, %2: face %3, edge %4, vertex %5, corner %6, face to the front %7").arg(p.x()).arg(p.y()).arg(is[0], is[1], is[2], is[3], is[4])
             << QString("around %1, %2: faces %3, edges %4, vertices %5").arg(p.x()).arg(p.y())
                  .arg(ids(view->selectFaces(x, y, 12, 8)), ids(view->selectEdges(x, y, 12, 8)), ids(view->selectVertices(x, y, 12, 8)));
      }
      return list;
    });
    qInfo("%d points; found %d faces, %d edges, %d vertices and %d corners; %d points beside the model", int(results.first.size()/2),
      int(found[0].size()), int(found[1].size()), int(found[2].size()), int(found[3].size()), nothing/2);
    const QString wrong = differences(results.first, results.second);
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    QVERIFY(nothing > 0);
    if ( model == "cube" ) {
      // Three faces are to the front. No point finds the others, but the hidden
      // edges and vertices are found where nothing is before them.
      QCOMPARE(int(found[0].size()), 3);
      QCOMPARE(int(found[3].size()), 12);
      QVERIFY(found[1].size() >= 9 && found[2].size() >= 7);
    }
    else for ( int i = 0; i < 4; i++ ) QVERIFY2(found[i].size() >= 10, qPrintable(QString::number(i)));
  }

  // The axes that move a vertex
  void picksAxes() {
    plain("cube");
    view->getLocatorPtr()->setActiveVertex(nth(window->mesh().getVertexList(), 0));
    camera() = PerspCamera(Vector3d(10, 10, 10), Vector3d(0, 0, 0), Vector3d(0, 1, 0));
    (void)picture(present); // the axes take the place of the vertex when they are drawn
    QSet<int> axes;
    const auto results = both<QStringList>([&]() {
      QStringList list;
      for ( QPoint p : grid(80, 60) ) {
        DLFLLocatorPtr locator = view->selectLocator(p.x(), view->height() - p.y());
        if ( locator ) axes.insert(locator->getSelectedAxis());
        list << QString("at %1, %2: axis %3").arg(p.x()).arg(p.y()).arg(locator ? locator->getSelectedAxis() : -1);
      }
      return list;
    });
    const QString wrong = differences(results.first, results.second);
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    QCOMPARE(int(axes.size()), 3);
    view->resetLocator();
  }

  void clicks_data() { addModels(); }
  void clicks() {
    QFETCH(QString, model);
    plain(model);
    QSet<QString> found;
    const auto results = both<QStringList>([&]() {
      QStringList list;
      for ( MainWindow::Mode mode : { MainWindow::SelectFace, MainWindow::SelectEdge, MainWindow::SelectVertex, MainWindow::MultiSelectCorner } ) {
        for ( QPoint p : grid(7, 5) ) {
          view->clearSelected();
          window->setMode(mode);
          QTest::mouseClick(view, Qt::LeftButton, Qt::NoModifier, p);
          list << QString("at %1, %2: ").arg(p.x()).arg(p.y()) + selection();
          found.insert(selection());
        }
      }
      return list;
    });
    const QString wrong = differences(results.first, results.second);
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    QVERIFY2(found.size() >= 10, qPrintable(QString::number(found.size())));
  }

  void drags_data() { addModels(); }
  void drags() {
    QFETCH(QString, model);
    plain(model);
    const int w = view->width(), h = view->height();
    // Everything, parts, from each corner to the other, a line, and nothing
    const QList<QLine> rectangles = { { 2, 2, w - 3, h - 3 }, { w/2, h/2, w*3/4, h*3/4 }, { w*2/3, h/2, w/3, h/4 }, { w/4, h*3/4, w/2, h/3 },
      { w*3/5, h/4, w*2/5, h*4/5 }, { w/5, h/2, w*4/5, h/2 }, { 2, 2, 12, 9 } };
    QStringList everything;
    const auto results = both<QStringList>([&]() {
      QStringList list;
      for ( MainWindow::Mode mask : { MainWindow::SelectFace, MainWindow::SelectEdge, MainWindow::SelectVertex, MainWindow::SelectCorner } )
        for ( const QLine& r : rectangles ) {
          window->setMode(mask);
          window->setMode(MainWindow::SelectionWindow);
          view->clearSelected();
          drag(r.p1(), r.p2());
          list << QString("from %1, %2 to %3, %4: ").arg(r.x1()).arg(r.y1()).arg(r.x2()).arg(r.y2()) + selection();
          if ( &r == &rectangles.first() )
            everything << QString("%1 %2 %3").arg(view->numSelectedFaces()).arg(view->numSelectedEdges()).arg(view->numSelectedVertices());
          if ( &r == &rectangles.last() ) everything << selection();
        }
      return list;
    });
    const QString wrong = differences(results.first, results.second);
    QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    // The first one selects the whole model, also what is hidden, and the last
    // one nothing. Corners can't be selected with a rectangle.
    DLFLObject& o = window->mesh();
    const QString none = "vertices -, edges -, faces -, corners -";
    const QStringList expected = { QString("%1 0 0").arg(o.num_faces()), none, QString("0 %1 0").arg(o.num_edges()), none,
      QString("0 0 %1").arg(o.num_vertices()), none, "0 0 0", none };
    QCOMPARE(everything, expected + expected);
  }

  // Of a torus of quads, that fills the view
  void times_data() {
    QTest::addColumn<int>("around");
    QTest::addColumn<int>("across");
    QTest::newRow("10,000 faces") << 125 << 80;
#ifdef NDEBUG
    QTest::newRow("50,000 faces") << 250 << 200;
    QTest::newRow("200,000 faces") << 500 << 400;
#endif
  }
  void times() {
    QFETCH(int, around);
    QFETCH(int, across);
    plain("cube");
    const QByteArray text = torus(around, across);
    QElapsedTimer opening;
    opening.start();
    open("large.obj", text);
    loaded = "large";
    QCOMPARE(int(window->mesh().num_faces()), around*across);
    lookFrom(Vector3d(10, 10, 10));
    view->recomputeNormals();
    qInfo("opened in %.1f s", opening.elapsed()/1e3);
    Timed timed(present);
    const struct { const char *name; int renderer; bool edges; } ways[] = {
      { "lighted, with edges (as at the start)", 2, true }, { "lighted, without edges", 2, false }, { "textured, without edges", 3, false } };
    for ( const auto& way : ways ) {
      useRenderer(way.renderer);
      GeometryRenderer::instance()->drawWireframe = way.edges;
      view->setDrawing(&timed);
      timed.milliseconds.clear(); // of the first picture
      QElapsedTimer total;
      total.start();
      while ( timed.milliseconds.size() < 5 || (timed.milliseconds.size() < 41 && total.elapsed() < 3000) ) view->repaint();
      std::vector<double>& ms = timed.milliseconds;
      std::sort(ms.begin(), ms.end());
      qInfo("TIME %s, %s: %.1f ms (median of %d pictures, %.1f to %.1f)", QTest::currentDataTag(), way.name,
        ms[ms.size()/2], int(ms.size()), ms.front(), ms.back());
      view->setDrawing(NULL);
      QVERIFY(otherColors(picture(present)) > view->width()*view->height()/10);
    }
    window->clearUndoList();
  }
};

int main(int argc, char **argv) {
#ifdef _MSC_VER
  _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
  _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
#endif
  // As in main.cc of the program
  QSurfaceFormat format;
  format.setVersion(2, 1);
  format.setDepthBufferSize(24);
  format.setSamples(4);
  QSurfaceFormat::setDefaultFormat(format);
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
  DrawingTests tests;
  const int result = QTest::qExec(&tests, argc, argv);
  QDir::setCurrent(start);
  return result;
}

#include "drawing_tests.moc"
