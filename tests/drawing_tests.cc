// Compares two ways of drawing the view and of picking with the mouse, in the
// same program on the same computer. The picking of OpenGL (FixedDrawing) is
// compared with the one that TopMod27 uses, CalculatedPicking; both draw the same
// way until there is another drawing.
//
// draws      two pictures of the same scene
// splits...  faces into triangles, also bad ones
// finds      everything in areas of several sizes, from all directions
// picks      what is found at a grid of points
// clicks     what real clicks select, in the window
// drags      what a rectangle selects, in the window
// times      how long drawing one picture takes; it only fails if nothing is drawn
// pickTimes  how long picking takes; in a Release build a click must be quick
//
// The two pickings must find the same, with the same depth. Comparing looks at each
// difference and fails if it doesn't find one of the causes that it knows.
//
// The pictures that differ are kept in the folder that TOPMOD_PICTURES names, if
// it is set. With TOPMOD_ALL_PICTURES=1, all are.

#include <QtTest>
#include <QtWidgets>
#include <QSurfaceFormat>

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <functional>
#include <map>

#include "CalculatedPicking.hh"
#include "FaceTriangles.hh"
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

// ---- The right answer, to compare a picking with: where the corners of a point,
// a line or a face are on the screen, without splitting faces

const double borderWidth = 0.001; // how far the rounding of OpenGL moves a corner at most, in pixels

struct Shape {
  std::vector<QPointF> points;   // y upwards
  std::vector<double> depths;
  std::vector<Vector3d> corners; // in the model
  bool known = true;             // false if a part is before the near plane
  bool flat = true;

  Shape() {}
  Shape(const ViewScene& scene, const std::vector<Vector3d>& c) : corners(c) {
    GLdouble model[16], proj[16];
    const GLint view[4] = { 0, 0, scene.width, scene.height };
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    scene.camera->SetProjection(scene.width, scene.height);
    glGetDoublev(GL_MODELVIEW_MATRIX, model);
    glGetDoublev(GL_PROJECTION_MATRIX, proj);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    Vector3d normal;
    double size = 0;
    for ( size_t i = 0; i < corners.size(); i++ ) {
      const Vector3d p = corners[i] - corners[0];
      size = qMax(size, norm(p));
      normal += p % (corners[(i + 1) % corners.size()] - corners[0]);
      GLdouble x, y, z;
      const double toEye = model[2]*corners[i][0] + model[6]*corners[i][1] + model[10]*corners[i][2] + model[14];
      if ( toEye > -1e-6 || gluProject(corners[i][0], corners[i][1], corners[i][2], model, proj, view, &x, &y, &z) != GL_TRUE || z < 0 || z > 1 ) { known = false; continue; }
      points.push_back({ x, y });
      depths.push_back(z);
    }
    if ( corners.size() > 3 ) {
      normalize(normal);
      for ( const Vector3d& p : corners ) if ( std::fabs((p - corners[0])*normal) > 1e-3*size ) flat = false;
    }
  }
  int size() const { return int(points.size()); }
  // Seen from the front, if the area is positive
  double area() const {
    double sum = 0;
    for ( int i = 1; i + 1 < size(); i++ ) sum += cross(points[0], points[i], points[i + 1])/2;
    return sum;
  }

  static double cross(QPointF a, QPointF b, QPointF c) { return (b.x() - a.x())*(c.y() - a.y()) - (b.y() - a.y())*(c.x() - a.x()); }
  bool contains(QPointF p) const {
    bool in = false;
    for ( int i = 0, k = size() - 1; i < size(); k = i++ ) {
      const QPointF a = points[i], b = points[k];
      if ( (a.y() > p.y()) != (b.y() > p.y()) && p.x() < (b.x() - a.x())*(p.y() - a.y())/(b.y() - a.y()) + a.x() ) in = !in;
    }
    return in;
  }
  bool concave() const {
    int left = 0, right = 0;
    for ( int i = 0; i < size() && size() > 3; i++ ) {
      const double c = cross(points[i], points[(i + 1) % size()], points[(i + 2) % size()]);
      if ( c > 1e-3 ) left++;
      if ( c < -1e-3 ) right++;
    }
    return left && right;
  }
  // The part of it inside the rectangle
  Shape cut(const QRectF& r) const {
    Shape s = *this;
    for ( int side = 0; side < 4; side++ ) {
      const auto in = [&](QPointF p) { return side == 0 ? p.x() - r.left() : side == 1 ? r.right() - p.x() : side == 2 ? p.y() - r.top() : r.bottom() - p.y(); };
      Shape next;
      for ( int i = 0; i < s.size(); i++ ) {
        const QPointF a = s.points[i], b = s.points[(i + 1) % s.size()];
        if ( in(a) >= 0 ) next.points.push_back(a);
        if ( (in(a) >= 0) != (in(b) >= 0) ) next.points.push_back(a + in(a)/(in(a) - in(b))*(b - a));
      }
      s.points = next.points;
    }
    return s;
  }
  // The border of the rectangle cuts it, and what OpenGL then splits again can have
  // a triangle that is turned the other way: in a face that isn't flat, or one so
  // thin that the rounding of its corners turns it over. Uncut, OpenGL
  // has the direction of the same face right.
  bool turnsWhenCut(const QRectF& r) const {
    bool inside = true;
    for ( QPointF p : points ) inside = inside && p.x() > r.left() && p.x() < r.right() && p.y() > r.top() && p.y() < r.bottom();
    if ( inside ) return false;
    const auto anyTriangle = [](const Shape& s, const std::function<bool(QPointF, QPointF, QPointF)>& is) {
      for ( int i = 0; i < s.size(); i++ )
        for ( int k = i + 1; k < s.size(); k++ )
          for ( int m = k + 1; m < s.size(); m++ ) if ( is(s.points[i], s.points[k], s.points[m]) ) return true;
      return false;
    };
    if ( !flat && anyTriangle(*this, [](QPointF a, QPointF b, QPointF c) { return cross(a, b, c) > 0; })
         && anyTriangle(*this, [](QPointF a, QPointF b, QPointF c) { return cross(a, b, c) < 0; }) ) return true;
    // Split from any corner, because that is up to the driver
    for ( int k = 0; k < size(); k++ ) for ( int i = 1; i + 1 < size(); i++ ) {
      Shape triangle;
      triangle.points = { points[k], points[(k + i) % size()], points[(k + i + 1) % size()] };
      if ( anyTriangle(triangle.cut(r), [&](QPointF a, QPointF b, QPointF c) {
             return std::fabs(cross(a, b, c)) <= 2*borderWidth*qMax(QLineF(a, b).length(), qMax(QLineF(b, c).length(), QLineF(c, a).length())); }) ) return true;
    }
    return false;
  }
  // The depth of the nearest part inside the rectangle, or 2 if nothing is.
  // With front, only of what isn't turned away.
  double nearest(const QRectF& r, bool front) const {
    if ( !flat ) return nearestSplit(r, front, 0); // such a face is what it is split into
    double depth = 2;
    const int n = size();
    if ( front && n > 2 && area() < 0 ) return 2;
    if ( n == 1 ) return points[0].x() >= r.left() && points[0].x() <= r.right() && points[0].y() >= r.top() && points[0].y() <= r.bottom() ? depths[0] : 2;
    for ( int i = 0; i < (n == 2 ? 1 : n); i++ ) {
      const QPointF a = points[i], d = points[(i + 1) % n] - a;
      double from = 0, to = 1;
      const auto side = [&](double start, double step, double low, double high) {
        if ( step == 0 ) { if ( start < low || start > high ) to = -1; return; }
        const double s = (low - start)/step, t = (high - start)/step;
        from = qMax(from, qMin(s, t)); to = qMin(to, qMax(s, t));
      };
      side(a.x(), d.x(), r.left(), r.right());
      side(a.y(), d.y(), r.top(), r.bottom());
      if ( from > to ) continue;
      for ( double t : { from, to } ) depth = qMin(depth, depths[i] + t*(depths[(i + 1) % n] - depths[i]));
    }
    if ( n < 3 ) return depth;
    // The corners of the rectangle, in the plane of the face: the depth on the
    // screen is a plane as well
    int off = 1;
    for ( int i = 2; i < n; i++ ) if ( QLineF(points[0], points[i]).length() > QLineF(points[0], points[off]).length() ) off = i;
    int third = 0;
    for ( int i = 1; i < n; i++ ) if ( std::fabs(cross(points[0], points[off], points[i])) > std::fabs(cross(points[0], points[off], points[third])) ) third = i;
    const double all = cross(points[0], points[off], points[third]);
    if ( std::fabs(all) < 1e-3 ) return depth; // seen from the side
    for ( QPointF p : { r.topLeft(), r.topRight(), r.bottomLeft(), r.bottomRight() } )
      if ( contains(p) ) {
        const double u = cross(points[0], p, points[third])/all, v = cross(points[0], points[off], p)/all;
        depth = qMin(depth, depths[0] + u*(depths[off] - depths[0]) + v*(depths[third] - depths[0]));
      }
    return depth;
  }
  // The same, of the triangles that the face is split into from this corner
  double nearestSplit(const QRectF& r, bool front, int corner) const {
    double depth = 2;
    const int n = size();
    for ( int i = 1; i + 1 < n; i++ ) {
      Shape triangle;
      for ( int k : { corner, corner + i, corner + i + 1 } ) { triangle.points.push_back(points[k % n]); triangle.depths.push_back(depths[k % n]); }
      depth = qMin(depth, triangle.nearest(r, front));
    }
    return depth;
  }
  // The nearest depth (2 for nothing) and the area of what is left, if OpenGL
  // doesn't split the face but cuts its outline at the borders of the rectangle as
  // a whole. What is left has one direction. Apple's OpenGL does that, in this order: another order gives
  // other depths. It is cut before the division by the distance, so this is also
  // right for a face that is partly before the near plane.
  std::pair<double, double> cutAsOutline(const ViewScene& scene, const QRectF& r) const {
    typedef std::array<double, 4> Point;
    double view[4][4], projection[4][4];
    scene.camera->getMatrices(scene.width, scene.height, view, projection);
    std::vector<Point> left;
    for ( const Vector3d& c : corners ) {
      double eye[4];
      for ( int i = 0; i < 4; i++ ) eye[i] = view[i][0]*c[0] + view[i][1]*c[1] + view[i][2]*c[2] + view[i][3];
      Point q;
      for ( int i = 0; i < 4; i++ ) q[i] = projection[i][0]*eye[0] + projection[i][1]*eye[1] + projection[i][2]*eye[2] + projection[i][3]*eye[3];
      q[0] = (q[0] + q[3])*scene.width/2;  // on the screen, times q[3]
      q[1] = (q[1] + q[3])*scene.height/2;
      left.push_back(q);
    }
    for ( int side = 0; side < 6; side++ ) { // y upwards, and QRectF calls the lowest y its top
      const auto in = [&](const Point& q) {
        return side == 0 ? q[1] - r.top()*q[3] : side == 1 ? r.bottom()*q[3] - q[1] : side == 2 ? r.right()*q[3] - q[0] : side == 3 ? q[0] - r.left()*q[3]
          : side == 4 ? q[3] + q[2] : q[3] - q[2]; };
      std::vector<Point> next;
      for ( size_t i = 0; i < left.size(); i++ ) {
        const Point& a = left[i], & b = left[(i + 1) % left.size()];
        const double inA = in(a), inB = in(b);
        if ( inA >= 0 ) next.push_back(a);
        if ( (inA >= 0) == (inB >= 0) ) continue;
        Point cut;
        for ( int k = 0; k < 4; k++ ) cut[k] = a[k] + inA/(inA - inB)*(b[k] - a[k]);
        next.push_back(cut);
      }
      left = next;
    }
    Shape rest;
    double depth = 2;
    for ( const Point& q : left ) {
      depth = qMin(depth, (q[2]/q[3] + 1)/2);
      rest.points.push_back({ q[0]/q[3], q[1]/q[3] });
    }
    return { depth, rest.area() };
  }
  // OpenGL found this depth, or 2 for nothing, because it cuts the face like that
  bool asOutline(const ViewScene& scene, const QRectF& r, bool front, double old, double limit) const {
    // With less than this left, in square pixels, the 32 bits of OpenGL decide its direction
    const double tiny = 0.001;
    // As everywhere, a tiny bit around the rectangle and inside it
    const double b = borderWidth;
    const auto larger = cutAsOutline(scene, r.adjusted(-b, -b, b, b)), same = cutAsOutline(scene, r), smaller = cutAsOutline(scene, r.adjusted(b, b, -b, -b));
    for ( const auto& cut : { larger, same, smaller } ) {
      if ( old == 2 && (cut.first == 2 || (front && cut.second < tiny)) ) return true;
      if ( old < 2 && std::fabs(old - cut.first) <= limit && (!front || cut.second > -tiny) ) return true;
    }
    return old < 2 && larger.first < 2 && smaller.first < 2 && (!front || same.second > -tiny)
      && old >= qMin(larger.first, smaller.first) - limit && old <= qMax(larger.first, smaller.first) + limit;
  }
  // A part of the rectangle is beside the face, and would be in it if its corners
  // that point inwards were filled
  bool notchIn(const QRectF& r) const {
    std::vector<QPointF> sorted = points, hull;
    std::sort(sorted.begin(), sorted.end(), [](QPointF a, QPointF b) { return a.x() < b.x() || (a.x() == b.x() && a.y() < b.y()); });
    for ( int half = 0; half < 2; half++ ) {
      const size_t start = hull.size();
      for ( QPointF p : sorted ) {
        while ( hull.size() >= start + 2 && cross(hull[hull.size() - 2], hull.back(), p) <= 0 ) hull.pop_back();
        hull.push_back(p);
      }
      hull.pop_back();
      std::reverse(sorted.begin(), sorted.end());
    }
    Shape filled;
    filled.points = hull;
    double left = 1e9, right = -1e9, bottom = 1e9, top = -1e9;
    for ( QPointF p : hull ) { left = qMin(left, p.x()); right = qMax(right, p.x()); bottom = qMin(bottom, p.y()); top = qMax(top, p.y()); }
    const QRectF part = r & QRectF(left, bottom, right - left, top - bottom);
    const int steps = 40;
    for ( int i = 0; i <= steps; i++ )
      for ( int k = 0; k <= steps; k++ ) {
        const QPointF p(part.left() + part.width()*i/steps, part.top() + part.height()*k/steps);
        if ( filled.contains(p) && !contains(p) ) return true;
      }
    return false;
  }
};
// Picks in both ways each time that something is picked, and finds the cause of
// everything that isn't the same. What is left has no known cause: wrong.
class Comparing : public FixedDrawing {
  FixedDrawing& present;
  ViewDrawing& other;

  static QString id(int axis) { return QString::number(axis); }
  static QString id(DLFLFaceVertexPtr corner) { return QString("%1 of face %2").arg(corner->vertex->getID()).arg(corner->getFacePtr()->getID()); }
  template <class T> static QString id(T *item) { return QString::number(item->getID()); }

  // Where it is on the screen
  static Shape shapeOf(const ViewScene& scene, DLFLVertexPtr v) { return Shape(scene, { v->coords }); }
  static Shape shapeOf(const ViewScene& scene, DLFLFaceVertexPtr corner) { return Shape(scene, { corner->vertex->coords }); }
  static Shape shapeOf(const ViewScene& scene, DLFLEdgePtr e) {
    DLFLFaceVertexPtr a, b;
    e->getFaceVertexPointers(a, b);
    return Shape(scene, { a->vertex->coords, b->vertex->coords });
  }
  static Shape shapeOf(const ViewScene& scene, DLFLFacePtr f) {
    std::vector<Vector3d> corners;
    f->getVertexCoords(corners);
    return Shape(scene, corners);
  }
  static Shape shapeOf(const ViewScene& scene, int axis) {
    const Vector3d start = scene.locator->vtx->coords;
    Vector3d end = start;
    end[axis] += 2;
    return Shape(scene, { start, end });
  }

  template <class T> std::vector<PickHit<T>> compare(const char *what, const ViewScene& scene, const PickArea& a,
      const std::vector<PickHit<T>>& first, const std::vector<PickHit<T>>& second, bool front = false) {
    std::map<T, std::pair<double, double>> hits;
    for ( const auto& h : first ) hits[h.item] = { h.depth/4294967295.0, 2 };
    for ( const auto& h : second ) hits.emplace(h.item, std::make_pair(2., 2.)).first->second.second = h.depth/4294967295.0;
    // An empty area is the whole view
    const QRectF r = a.width > 0 && a.height > 0 ? QRectF(a.x - a.width/2.0, a.y - a.height/2.0, a.width, a.height) : QRectF(0, 0, scene.width, scene.height);
    // OpenGL calculates with 32 bits. An error in the distance to the camera
    // changes the depth more, the closer it is: with the near plane at n, the
    // distance is n/(1 - depth).
    const double distance = norm(scene.camera->getEye() - scene.camera->getCenter()), nearPlane = qMin(0.1, 0.1*distance);
    const double b = borderWidth;
    for ( const auto& hit : hits ) {
      const T item = hit.first;
      const double old = hit.second.first, now = hit.second.second, nearest = qMin(old, now), apart = std::fabs(old - now);
      const double limit = 3e-7 + 4*FLT_EPSILON*distance*(1 - nearest)*(1 - nearest)/nearPlane;
      compared++;
      const Shape shape = shapeOf(scene, item);
      const bool concave = shape.known && shape.flat && shape.concave();
      if ( apart <= limit && !concave ) { furthest = qMax(furthest, apart); continue; }
      const auto say = [&](const QString& why) {
        wrong << QString("%1 %2 at %3, %4 in %5 x %6: depth %7 by OpenGL, %8 calculated (2 is not found), %9").arg(what, id(item)).arg(a.x).arg(a.y)
          .arg(a.width).arg(a.height).arg(old, 0, 'g', 10).arg(now, 0, 'g', 10).arg(why);
      };
      const auto isOutline = [&]() {
        if ( shape.corners.size() < 3 || (shape.flat && !front) ) return false; // then it makes no difference
        return shape.asOutline(scene, r, front, old, limit);
      };
      if ( !shape.known && isOutline() ) { outlines++; continue; }
      if ( !shape.known ) { say("and the right answer isn't known"); continue; }
      // The right answer, a tiny bit around the area and inside it
      const double larger = shape.nearest(r.adjusted(-b, -b, b, b), front), smaller = shape.nearest(r.adjusted(b, b, -b, -b), front);
      const auto isRight = [&](double depth) { return depth >= larger - limit && depth <= smaller + limit; };
      if ( !isRight(now) ) { say(QString("and %1 to %2 is right").arg(larger, 0, 'g', 10).arg(smaller, 0, 'g', 10)); continue; }
      if ( concave ) checked++;
      if ( apart <= limit ) continue;
      // Right on the border of the area, the rounding decides whether something is
      // found, and how much of a line that goes away from the camera
      if ( isRight(old) ) { borders++; continue; }
      // There, it also decides which way what is left of a face is turned
      if ( front && shape.nearest(r.adjusted(-b, -b, b, b), false) < 2 && shape.nearest(r.adjusted(b, b, -b, -b), false) == 2 ) { borders++; continue; }
      // OpenGL splits a face from its first corner. If the face is concave, its
      // triangles also lie in the notches, and there some are turned over: it
      // finds a face to the front that is turned away.
      if ( concave && front && shape.area() < 0 ) { turned++; continue; }
      if ( concave && shape.notchIn(r) ) { notches++; continue; }
      if ( front && now == 2 && (shape.turnsWhenCut(r) || shape.turnsWhenCut(r.adjusted(b, b, -b, -b))) ) { cuts++; continue; }
      // Which triangles a bent face is split into is up to the driver: Mesa splits a
      // face of four corners along the other diagonal. Then OpenGL has exactly
      // the depth of that.
      bool otherSplit = false;
      for ( int k = 1; k < shape.size() && !shape.flat && !otherSplit; k++ )
        otherSplit = old >= shape.nearestSplit(r.adjusted(-b, -b, b, b), front, k) - limit && old <= shape.nearestSplit(r.adjusted(b, b, -b, -b), front, k) + limit;
      if ( otherSplit ) { splits++; continue; }
      if ( isOutline() ) { outlines++; continue; }
      say(QString("which only the second one has right, for no known reason (%1 corners, %2, area %3)").arg(shape.size()).arg(shape.flat ? "flat" : "bent").arg(shape.area()));
    }
    // In the same order
    std::vector<T> orders[2];
    for ( const auto& h : first ) if ( hits[h.item].second < 2 ) orders[0].push_back(h.item);
    for ( const auto& h : second ) if ( hits[h.item].first < 2 ) orders[1].push_back(h.item);
    if ( orders[0] != orders[1] ) wrong << QString("%1 at %2, %3: another order").arg(what).arg(a.x).arg(a.y);
    // With all depths the same but for the rounding, another nearest one is as near
    const auto nearer = [](const PickHit<T>& p, const PickHit<T>& q) { return p.depth < q.depth; };
    if ( !first.empty() && !second.empty() ) {
      const T one = std::min_element(first.begin(), first.end(), nearer)->item, two = std::min_element(second.begin(), second.end(), nearer)->item;
      if ( one != two && hits[one].second < 2 && std::fabs(hits[one].second - hits[two].second) <= 1e-6 ) ties++;
    }
    return second;
  }

public :
  QStringList wrong;
  int compared, checked, notches, turned, cuts, splits, outlines, borders, ties;
  double furthest;

  Comparing(FixedDrawing& p, ViewDrawing& o) : present(p), other(o) { start(); }
  void start() { wrong.clear(); compared = checked = notches = turned = cuts = splits = outlines = borders = ties = 0; furthest = 0; }
  // How often OpenGL has something else, or could choose something else
  int causes() const { return notches + turned + cuts + splits + outlines + borders + ties; }
  // What it found, for the log
  void report() const {
    qInfo("PICKS %s, %s: %d compared, %d wrong, depths up to %.2g apart; %d of concave faces are right, where OpenGL has %d in a notch and %d turned away; "
      "%d turned over where the border cuts them; %d bent and split in another way; %d cut as a whole; %d on the border; %d times as near as another", QTest::currentTestFunction(), QTest::currentDataTag(),
      compared, int(wrong.size()), furthest, checked, notches, turned, cuts, splits, outlines, borders, ties);
  }
  QString text() const { return QString("%1 differ:\n").arg(wrong.size()) + wrong.mid(0, 12).join('\n'); }

  std::vector<PickHit<DLFLVertexPtr>> pickVertices(const ViewScene& s, const PickArea& a) override {
    return compare("vertex", s, a, present.pickVertices(s, a), other.pickVertices(s, a)); }
  std::vector<PickHit<DLFLEdgePtr>> pickEdges(const ViewScene& s, const PickArea& a) override {
    return compare("edge", s, a, present.pickEdges(s, a), other.pickEdges(s, a)); }
  std::vector<PickHit<DLFLFacePtr>> pickFaces(const ViewScene& s, const PickArea& a, bool front) override {
    return compare(front ? "face to the front" : "face", s, a, present.pickFaces(s, a, front), other.pickFaces(s, a, front), front); }
  std::vector<PickHit<DLFLFaceVertexPtr>> pickCorners(const ViewScene& s, const PickArea& a, DLFLFacePtr f) override {
    return compare("corner", s, a, present.pickCorners(s, a, f), other.pickCorners(s, a, f)); }
  std::vector<PickHit<int>> pickAxes(const ViewScene& s, const PickArea& a) override {
    return compare("axis", s, a, present.pickAxes(s, a), other.pickAxes(s, a)); }
};

}

class DrawingTests : public QObject {
  Q_OBJECT

  Window *window;
  GLWidget *view;
  QTemporaryDir dir;
  QString pictures, loaded;
  QHash<QString, QImage> plainPictures;

  // The two that are compared. They still draw the same way.
  FixedDrawing present;
  CalculatedPicking other;
  Comparing comparing{present, other};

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
    comparing.start();
    view->setDrawing(&comparing);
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
    QVERIFY(window->loadTexture(dir.filePath("texture.png")));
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

  // ---- Picking

  // Splits a flat face, given on the plane, and checks that its triangles cover it
  // once: all are turned as the face is, and their areas make up its area
  void splitsRight(const QList<QPointF>& face, const char *name) {
    const int n = int(face.size());
    for ( bool turnedOver : { false, true } )
      for ( int start = 0; start < n; start += qMax(1, n/12) ) {
        std::vector<Vector3d> corners;
        for ( int i = 0; i < n; i++ ) {
          const QPointF p = face[turnedOver ? (start + n - i) % n : (start + i) % n];
          // A plane at an angle, far from the origin
          corners.push_back(Vector3d(50, -20, 30) + p.x()*normalized(Vector3d(1, 2, 0.5)) + p.y()*normalized(Vector3d(1, 2, 0.5) % Vector3d(0.3, -1, 2)));
        }
        std::vector<int> t;
        splitFace(corners, t);
        QVERIFY2(int(t.size()) == 3*(n - 2), name);
        Vector3d all;
        for ( int i = 0; i < n; i++ ) all += (corners[i] - corners[0]) % (corners[(i + 1) % n] - corners[0]);
        double area = 0;
        for ( size_t i = 0; i < t.size(); i += 3 ) {
          const double part = ((corners[t[i + 1]] - corners[t[i]]) % (corners[t[i + 2]] - corners[t[i]]))*normalized(all);
          QVERIFY2(part >= -1e-9*norm(all), qPrintable(QString("%1: triangle %2 is turned over").arg(name).arg(i/3)));
          area += part;
        }
        QVERIFY2(std::fabs(area - norm(all)) <= 1e-9*norm(all), name);
      }
  }
  static QList<QPointF> star(int points, double inner) {
    QList<QPointF> all;
    for ( int i = 0; i < 2*points; i++ ) { const double r = i % 2 ? inner : 2; all << QPointF(r*std::cos(i*M_PI/points), r*std::sin(i*M_PI/points)); }
    return all;
  }
  void splitsFaces() {
    splitsRight({ { 0, 0 }, { 4, 0 }, { 1, 1 }, { 0, 4 } }, "arrow");
    splitsRight({ { 0, 0 }, { 3, 0 }, { 3, 1 }, { 1, 1 }, { 1, 3 }, { 0, 3 } }, "L");
    // With corners in the middle of its sides, also where these end in a notch
    splitsRight({ { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 3, 1 }, { 2, 1 }, { 1, 1 }, { 1, 2 }, { 1, 3 }, { 0, 3 }, { 0, 1 } }, "L, straight corners");
    splitsRight({ { 0, 0 }, { 4, 0 }, { 4, 3 }, { 3, 3 }, { 3, 1 }, { 1, 1 }, { 1, 3 }, { 0, 3 } }, "U");
    splitsRight(star(5, 0.8), "star");
    splitsRight(star(700, 1.5), "large star");
    QList<QPointF> comb = { { 0, -1 } }, spiral;
    comb << QPointF(40, -1);
    for ( int i = 20; i > 0; i-- ) comb << QPointF(2*i, 5) << QPointF(2*i - 1, 0);
    comb << QPointF(0, 5);
    splitsRight(comb, "comb");
    for ( int i = 0; i <= 80; i++ ) spiral << QPointF((1 + 0.1*i)*std::cos(0.25*i), (1 + 0.1*i)*std::sin(0.25*i));
    for ( int i = 80; i >= 0; i-- ) spiral << QPointF((0.4 + 0.1*i)*std::cos(0.25*i), (0.4 + 0.1*i)*std::sin(0.25*i));
    splitsRight(spiral, "spiral");
  }

  // These are split from their first corner, as before
  void splitsBadFaces() {
    const double nan = qQNaN(), inf = qInf();
    std::vector<Vector3d> crossed, big;
    for ( int i = 0; i < 4001; i++ ) crossed.push_back(Vector3d(std::cos(i*2.5), std::sin(i*2.5), 0)); // a star of lines
    const std::vector<std::pair<const char*, std::vector<Vector3d>>> faces = {
      { "not flat", { { 0, 0, 0 }, { 3, 0, 1 }, { 1, 1, 0 }, { 0, 3, 1 }, { -1, 1, 2 } } },
      { "one point", std::vector<Vector3d>(6, Vector3d(1, 2, 3)) },
      { "a line", { { 0, 0, 0 }, { 1, 1, 1 }, { 2, 2, 2 }, { 3, 3, 3 }, { 1.5, 1.5, 1.5 } } },
      { "equal points", { { 0, 0, 0 }, { 3, 0, 0 }, { 3, 0, 0 }, { 1, 1, 0 }, { 0, 3, 0 } } },
      { "a hole with a bridge", { { 0, 0, 0 }, { 4, 0, 0 }, { 4, 4, 0 }, { 0, 4, 0 }, { 0, 0, 0 }, { 1, 1, 0 }, { 1, 3, 0 }, { 3, 3, 0 }, { 3, 1, 0 }, { 1, 1, 0 } } },
      { "no area, two halves", { { 0, 0, 0 }, { 1, 1, 0 }, { 1, 0, 0 }, { 0, 1, 0 } } },
      { "no number", { { 0, 0, 0 }, { nan, 0, 0 }, { 1, 1, 0 }, { 0, 3, 0 } } },
      { "endless", { { 0, 0, 0 }, { inf, 0, 0 }, { 1, 1, 0 }, { 0, 3, 0 } } },
      { "crosses itself", crossed } };
    for ( const auto& [name, corners] : faces ) {
      std::vector<int> t, expected;
      QElapsedTimer timer;
      timer.start();
      splitFace(corners, t);
      QVERIFY2(timer.elapsed() < 10000, name);
      for ( int i = 1; i + 1 < int(corners.size()); i++ ) for ( int k : { 0, i, i + 1 } ) expected.push_back(k);
      QVERIFY2(t == expected, name);
    }
    for ( size_t n : { 0, 1, 2 } ) {
      std::vector<int> t = { 7 };
      splitFace(std::vector<Vector3d>(n), t);
      QVERIFY(t.empty());
    }
    // Any corners at all, some of them at the same place
    QRandomGenerator random(7);
    for ( int i = 0; i < 3000; i++ ) {
      std::vector<Vector3d> corners;
      const int n = 3 + random.bounded(12), grid = 2 + random.bounded(5);
      for ( int k = 0; k < n; k++ ) corners.push_back(Vector3d(random.bounded(grid), random.bounded(grid), i % 3 ? 0 : 1e-3*random.bounded(grid)));
      std::vector<int> t;
      splitFace(corners, t);
      QCOMPARE(int(t.size()), 3*(n - 2));
      for ( int k : t ) QVERIFY(k >= 0 && k < n);
    }
  }

  // What the camera calculates is what it gives to OpenGL
  void matrices() {
    plain("holes");
    for ( const Extra& e : std::as_const(directions) ) {
      plain("holes");
      e.show();
      GLdouble glModel[16], glProj[16]; GLint area[4];
      view->getView(glModel, glProj, area);
      double model[4][4], proj[4][4];
      camera().getMatrices(view->width(), view->height(), model, proj);
      for ( int row = 0; row < 4; row++ )
        for ( int c = 0; c < 4; c++ ) {
          QVERIFY2(std::fabs(model[row][c] - glModel[4*c + row]) <= 1e-5*(1 + std::fabs(model[row][c])), e.name);
          QVERIFY2(std::fabs(proj[row][c] - glProj[4*c + row]) <= 1e-5*(1 + std::fabs(proj[row][c])), e.name);
        }
    }
  }

  // Everything that the two pickings find, with its depth, at a grid of points
  // and in areas of several sizes
  void finds_data() {
    QTest::addColumn<QString>("model");
    QTest::addColumn<QString>("direction");
    // With TOPMOD_FINDS_PART=2/6, only the second sixth of the rows
    const QStringList part = qEnvironmentVariable("TOPMOD_FINDS_PART", "1/1").split('/');
    int row = 0;
    const auto add = [&](const QString& model, const QString& direction) {
      if ( row++ % part.value(1).toInt() == part[0].toInt() - 1 )
        QTest::newRow(qPrintable(direction.isEmpty() ? model : model + ", " + direction)) << model << direction;
    };
    for ( const QString& model : models ) {
      add(model, QString());
      for ( const Extra& e : std::as_const(directions) ) add(model, e.name);
    }
  }
  void finds() {
    QFETCH(QString, model);
    QFETCH(QString, direction);
    plain(model);
    for ( const Extra& e : std::as_const(directions) ) if ( direction == e.name ) e.show();
    view->makeCurrent();
    const ViewScene scene = view->scene();
    comparing.start();
    const QList<QPoint> points = grid(13, 10);
    for ( QPoint p : points )
      for ( QSize size : { QSize(2, 2), QSize(10, 10), QSize(40, 30), QSize(300, 200) } ) {
        const PickArea a = { p.x(), view->height() - p.y(), size.width(), size.height() };
        comparing.pickFaces(scene, a, false);
        comparing.pickFaces(scene, a, true);
        comparing.pickEdges(scene, a);
        comparing.pickVertices(scene, a);
        if ( size.width() == 40 )
          for ( auto f = window->mesh().beginFace(); f != window->mesh().endFace() && std::distance(window->mesh().beginFace(), f) < 30; ++f )
            comparing.pickCorners(scene, a, *f);
      }
    // The whole view: an empty area, as OpenGL has it
    comparing.pickFaces(scene, { 100, 100, 0, 10 }, false);
    comparing.report();
    QVERIFY2(comparing.wrong.isEmpty(), qPrintable(comparing.text()));
    QVERIFY(comparing.compared > 100);
    if ( model == "concave" ) QVERIFY(comparing.checked > 100);
  }

  // Faces of one corner and of two, which are points and lines
  void findsFacesOfFewCorners() {
    plain("cube");
    const auto again = qScopeGuard([this]() { loaded.clear(); });
    DLFLObject& o = window->mesh();
    o.createPointSphere(Vector3d(1.8, 1.2, 0));
    DLFLFaceVertexPtr a = o.createPointSphere(Vector3d(-2, 0.5, 1)), b = o.createPointSphere(Vector3d(0, 2, 1));
    DLFL::insertEdge(&o, a, b);
    int few[3] = { 0, 0, 0 };
    for ( auto f = o.beginFace(); f != o.endFace(); ++f ) if ( (*f)->size() < 3 ) few[(*f)->size()]++;
    QCOMPARE(few[1], 1);
    QCOMPARE(few[2], 1);
    view->makeCurrent();
    const ViewScene scene = view->scene();
    comparing.start();
    int found[3] = { 0, 0, 0 };
    for ( QPoint p : grid(40, 30) )
      for ( bool front : { false, true } )
        for ( const auto& hit : comparing.pickFaces(scene, { p.x(), view->height() - p.y(), 14, 14 }, front) )
          if ( hit.item->size() < 3 ) found[hit.item->size()]++;
    comparing.report();
    QVERIFY2(comparing.wrong.isEmpty(), qPrintable(comparing.text()));
    QVERIFY(found[1] > 0 && found[2] > 10);
  }

  // A corner that isn't a number, or is endlessly far away: what has it isn't found,
  // unless a triangle of it is all right, and the rest is found as before
  void findsNothingWithoutAPlace() {
    for ( double bad : { qQNaN(), qInf(), 1e300 } ) {
      loaded.clear();
      plain("cube");
      const auto again = qScopeGuard([this]() { loaded.clear(); });
      DLFLObject& o = window->mesh();
      const DLFLVertexPtr v = o.firstVertex();
      const ViewScene scene = view->scene();
      const PickArea all = { view->width()/2, view->height()/2, view->width(), view->height() };
      v->coords[1] = bad;
      QCOMPARE(int(other.pickVertices(scene, all).size()), 7);
      const auto edges = other.pickEdges(scene, all);
      for ( const auto& hit : edges ) {
        DLFLFaceVertexPtr a, b;
        hit.item->getFaceVertexPointers(a, b);
        QVERIFY(bad == 1e300 || (a->vertex != v && b->vertex != v));
      }
      QVERIFY(edges.size() >= 9);
      const auto faces = other.pickFaces(scene, all, false);
      QVERIFY(faces.size() >= 3 && faces.size() <= 6);
      if ( bad != 1e300 ) for ( const auto& hit : faces ) QVERIFY(hit.depth > 4e9); // not right before the camera
      for ( QPoint p : { QPoint(380, 240), QPoint(300, 200) } ) other.pickFaces(scene, { p.x(), p.y(), 2, 2 }, true);
      v->coords[1] = 1;
    }
  }

  // A click in a notch doesn't find the face around it. OpenGL finds it.
  void clicksInNotches() {
    plain("concave");
    lookFrom(Vector3d(0, 0, 10));
    view->grabFramebuffer();
    GLdouble model[16], proj[16], x, y, z; GLint area[4];
    view->getView(model, proj, area);
    // In the L, and between the points of the star; then places on both
    const double inside = 1.2, angle = M_PI/5;
    const QList<QPointF> notches = { { 2.4, 1.2 }, { 1.8, 0.1 }, { 3.2, 1.0 }, { inside*std::sin(angle) - 2, inside*std::cos(angle) },
      { inside*std::sin(3*angle) - 2, inside*std::cos(3*angle) }, { -2, -inside }, { inside*std::sin(-angle) - 2, inside*std::cos(angle) } };
    const QList<QPointF> bodies = { { 1, 1.8 }, { 1, -1 }, { 3.3, -1 }, { -2, 0 }, { -2, 1.7 }, { -2 + 1.6*std::sin(2*angle), 1.6*std::cos(2*angle) } };
    int wrongBefore = 0;
    for ( const QList<QPointF>& places : { notches, bodies } )
      for ( const QPointF& p : places ) {
        QCOMPARE(gluProject(p.x(), p.y(), 0.5, model, proj, area, &x, &y, &z), GL_TRUE);
        const QPoint at(qRound(x), qRound(view->height() - y));
        DLFLFacePtr found[2];
        int i = 0;
        for ( ViewDrawing *drawing : { static_cast<ViewDrawing*>(&present), static_cast<ViewDrawing*>(&other) } ) {
          view->setDrawing(drawing);
          view->clearSelected();
          window->setMode(MainWindow::SelectFace);
          QTest::mouseClick(view, Qt::LeftButton, Qt::NoModifier, at);
          found[i++] = view->numSelectedFaces() ? *view->getSelectedFaces().begin() : NULL;
        }
        view->setDrawing(NULL);
        const QByteArray where = QString("at %1, %2 of the model").arg(p.x()).arg(p.y()).toLatin1();
        if ( places == bodies ) {
          QVERIFY2(found[1] != NULL && found[1]->size() > 4, where);
          QCOMPARE(found[1], found[0]);
        }
        else {
          // A side of the plate can be behind the notch, but not its front or back
          QVERIFY2(found[1] == NULL || found[1]->size() == 4, where);
          if ( found[0] != found[1] ) wrongBefore++;
        }
      }
    qInfo("OpenGL finds a face in %d of %d notches", wrongBefore, int(notches.size()));
    QVERIFY(wrongBefore > 0);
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
    comparing.report();
    QVERIFY2(comparing.wrong.isEmpty(), qPrintable(comparing.text()));
    // Without a cause that lies in OpenGL, what is selected is the same
    if ( !comparing.causes() ) {
      const QString wrong = differences(results.first, results.second);
      QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    }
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
    comparing.report();
    QVERIFY2(comparing.wrong.isEmpty(), qPrintable(comparing.text()));
    // Without a cause that lies in OpenGL, what is selected is the same
    if ( !comparing.causes() ) {
      const QString wrong = differences(results.first, results.second);
      QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    }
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
    comparing.report();
    QVERIFY2(comparing.wrong.isEmpty(), qPrintable(comparing.text()));
    // Without a cause that lies in OpenGL, what is selected is the same
    if ( !comparing.causes() ) {
      const QString wrong = differences(results.first, results.second);
      QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    }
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
    comparing.report();
    QVERIFY2(comparing.wrong.isEmpty(), qPrintable(comparing.text()));
    // Without a cause that lies in OpenGL, what is selected is the same
    if ( !comparing.causes() ) {
      const QString wrong = differences(results.first, results.second);
      QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
    }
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

  // One click and a large rectangle, on the torus of the test above
  void pickTimes_data() { times_data(); }
  void pickTimes() {
    QFETCH(int, around);
    QFETCH(int, across);
    plain("cube");
    open("large.obj", torus(around, across));
    loaded = "large";
    QCOMPARE(int(window->mesh().num_faces()), around*across);
    lookFrom(Vector3d(10, 10, 10));
    view->makeCurrent();
    const ViewScene scene = view->scene();
    // On the ring, in front of the hole
    const int x = view->width()/2, y = view->height()/4, w = view->width(), h = view->height();
    const PickArea large = { w/2, h/2, w*9/10, h*9/10 };
    const struct { const char *name; bool click; std::function<size_t(ViewDrawing&)> pick; } kinds[] = {
      { "a click on a face", true, [&](ViewDrawing& d) { return d.pickFaces(scene, { x, y, 2, 2 }, false).size(); } },
      { "a click on a face to the front", true, [&](ViewDrawing& d) { return d.pickFaces(scene, { x, y, 2, 2 }, true).size(); } },
      { "a click on an edge", true, [&](ViewDrawing& d) { return d.pickEdges(scene, { x, y, 10, 10 }).size(); } },
      { "a click on a vertex", true, [&](ViewDrawing& d) { return d.pickVertices(scene, { x, y, 30, 30 }).size(); } },
      { "a large rectangle, faces", false, [&](ViewDrawing& d) { return d.pickFaces(scene, large, false).size(); } },
      { "a large rectangle, edges", false, [&](ViewDrawing& d) { return d.pickEdges(scene, large).size(); } },
      { "a large rectangle, vertices", false, [&](ViewDrawing& d) { return d.pickVertices(scene, large).size(); } } };
    if ( window->mesh().num_faces() <= 50000 ) {
      // As large models are divided among threads
      comparing.start();
      for ( const auto& kind : kinds ) kind.pick(comparing);
      comparing.report();
      QVERIFY2(comparing.wrong.isEmpty(), qPrintable(comparing.text()));
    }
    QStringList slow;
    for ( const auto& kind : kinds ) {
      double median[2];
      size_t found[2];
      int i = 0;
      for ( ViewDrawing *drawing : { static_cast<ViewDrawing*>(&present), static_cast<ViewDrawing*>(&other) } ) {
        std::vector<double> ms;
        QElapsedTimer total;
        total.start();
        while ( ms.size() < 5 || (ms.size() < 21 && total.elapsed() < 1000) ) {
          QElapsedTimer timer;
          timer.start();
          found[i] = kind.pick(*drawing);
          ms.push_back(timer.nsecsElapsed()/1e6);
        }
        std::sort(ms.begin(), ms.end());
        median[i++] = ms[ms.size()/2];
      }
      qInfo("TIME %s, %s: %.1f ms with OpenGL, %.1f ms calculated; %d and %d found", QTest::currentDataTag(), kind.name, median[0], median[1], int(found[0]), int(found[1]));
      QVERIFY(found[1] > 0);
      if ( kind.click && median[1] >= 50 ) slow << kind.name;
    }
#ifdef NDEBUG
    QVERIFY2(slow.isEmpty(), qPrintable("50 ms or more: " + slow.join(", ")));
#endif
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
