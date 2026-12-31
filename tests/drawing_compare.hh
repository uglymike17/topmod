// Compares two pictures of the view, and has the models for that: for drawing_tests.cc
// and rhi_tests.cc.

#ifndef DRAWING_COMPARE_HH
#define DRAWING_COMPARE_HH

#include <QtGui>

#include <algorithm>
#include <cmath>
#include <vector>

#include "GLWidget.hh"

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

  bool tooMuch(double box = boxTolerance) const { return !sameSize || pixels > allowed || worstBox > box; }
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

inline Difference comparePictures(const QImage& a, const QImage& b) {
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
inline QImage besides(QImage a, QImage b) {
  a.setDevicePixelRatio(1); // else QPainter draws them smaller
  b.setDevicePixelRatio(1);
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

const QStringList models = { "cube", "holes", "concave", "joined", "colored", "generated" };

// A star of 5 points and an L, each as a plate: their fronts and backs are faces
// with corners that point inwards
inline QByteArray concaveModel() {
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

// Boxes, each from one corner to the other. One that is inside out is a hollow.
struct Box { double low[3], high[3]; bool insideOut; };
inline QByteArray boxes(const QList<Box>& list) {
  QByteArray points, faces;
  int first = 1;
  for ( const Box& box : list ) {
    for ( int i = 0; i < 8; i++ )
      points += QString("v %1 %2 %3\n").arg(i & 1 ? box.high[0] : box.low[0]).arg(i & 2 ? box.high[1] : box.low[1]).arg(i & 4 ? box.high[2] : box.low[2]).toLatin1();
    const int sides[6][4] = { { 0, 2, 3, 1 }, { 4, 5, 7, 6 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 4, 6, 2 }, { 1, 3, 7, 5 } };
    for ( const auto& side : sides ) {
      faces += 'f';
      for ( int k = 0; k < 4; k++ ) faces += ' ' + QByteArray::number(first + side[box.insideOut ? 3 - k : k]);
      faces += '\n';
    }
    first += 8;
  }
  return points + faces;
}
// A plate with two hollows and a box that stands on it. An edge joins each of them
// to the top of the plate, which becomes one face with three holes.
const QList<Box> plateBoxes = { { { -3, -2, 0 }, { 3, 2, 1 }, false }, { { -2.5, -1.5, 0.3 }, { -1, 1, 1 }, true },
  { { -0.5, -1.5, 0.5 }, { 0.5, 0.5, 1 }, true }, { { 1.5, -1, 1 }, { 2.5, 1, 1.8 }, false } };

// A torus of n by m quads, with a place in the texture for every corner
inline QByteArray torus(int n, int m) {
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
inline QImage texture() {
  QImage image(64, 64, QImage::Format_RGB32);
  for ( int y = 0; y < 64; y++ )
    for ( int x = 0; x < 64; x++ )
      image.setPixel(x, y, qMin(x, y) < 2 || qMax(x, y) > 61 ? qRgb(200, 90, 150) : (x/8 + y/8) % 2 ? qRgb(4*x, 4*y, 60) : x < 32 ? qRgb(230, 200, 40) : qRgb(40, 160, 220));
  return image;
}

// Another color in each corner, so that it isn't the same turned or mirrored
inline QRgb quarter(double u, double v) {
  return v > 0.5 ? (u < 0.5 ? qRgb(220, 30, 30) : qRgb(30, 200, 40)) : (u < 0.5 ? qRgb(40, 50, 230) : qRgb(230, 210, 30));
}
inline QImage quarters(int size) {
  QImage image(size, size, QImage::Format_RGB32);
  for ( int y = 0; y < size; y++ ) for ( int x = 0; x < size; x++ ) image.setPixel(x, y, quarter((x + 0.5)/size, 1 - (y + 0.5)/size));
  return image;
}
inline bool sameShade(QRgb a, QRgb b, int most = 8) {
  return qAbs(qRed(a) - qRed(b)) <= most && qAbs(qGreen(a) - qGreen(b)) <= most && qAbs(qBlue(a) - qBlue(b)) <= most;
}
// This outline as a plate, with its front at z = 0.5. With coordinates, the front
// has those and all else has none.
inline QByteArray plate(const QList<QPointF>& outline, const QList<QPointF>& coordinates = {}) {
  const int n = int(outline.size());
  QByteArray points, sides, front = "f", back = "f";
  for ( double z : { 0.5, -0.5 } ) for ( const QPointF& p : outline ) points += QString("v %1 %2 %3\n").arg(p.x()).arg(p.y()).arg(z).toLatin1();
  for ( const QPointF& c : coordinates ) points += QString("vt %1 %2\n").arg(c.x()).arg(c.y()).toLatin1();
  for ( int i = 0; i < n; i++ ) {
    const int next = (i + 1) % n;
    front += ' ' + QByteArray::number(i + 1) + (coordinates.isEmpty() ? QByteArray() : '/' + QByteArray::number(i + 1));
    back += ' ' + QByteArray::number(2*n - i);
    sides += QString("f %1 %2 %3 %4\n").arg(i + 1).arg(n + i + 1).arg(n + next + 1).arg(next + 1).toLatin1();
  }
  return points + front + '\n' + back + '\n' + sides;
}
// The front of a shape, in a rectangle from (-1.5, -1) to (1.5, 1)
inline QList<QPointF> outlineOf(const QString& shape) {
  if ( shape == "triangle" ) return { { -1.5, -1 }, { 1.5, -1 }, { 0.3, 1 } };
  if ( shape == "square" ) return { { 1.5, -1 }, { 1.5, 1 }, { -1.5, 1 }, { -1.5, -1 } };
  QList<QPointF> twelve;
  for ( int i = 0; i < 12; i++ ) twelve << QPointF(1.5*std::cos(i*M_PI/6), std::sin(i*M_PI/6));
  return twelve;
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
  bool isCurrent(const ViewScene& s) override { return d.isCurrent(s); }
  void release() override { d.release(); }
  std::vector<PickHit<DLFLVertexPtr>> pickVertices(const ViewScene& s, const PickArea& a) override { return d.pickVertices(s, a); }
  std::vector<PickHit<DLFLEdgePtr>> pickEdges(const ViewScene& s, const PickArea& a) override { return d.pickEdges(s, a); }
  std::vector<PickHit<DLFLFacePtr>> pickFaces(const ViewScene& s, const PickArea& a, bool front) override { return d.pickFaces(s, a, front); }
  std::vector<PickHit<DLFLFaceVertexPtr>> pickCorners(const ViewScene& s, const PickArea& a, DLFLFacePtr f) override { return d.pickCorners(s, a, f); }
  std::vector<PickHit<int>> pickAxes(const ViewScene& s, const PickArea& a) override { return d.pickAxes(s, a); }
};

#endif
