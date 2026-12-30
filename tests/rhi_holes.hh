// Which difference between two pictures is a hole in the first one: for rhi_tests.cc, on
// a Mac whose OpenGL is Apple's software. That leaves out pieces of faces that the near
// plane or the border of the view cuts.
//
// It calculates from the model what is seen at a pixel, without any graphics API.

#ifndef RHI_HOLES_HH
#define RHI_HOLES_HH

#include "drawing_compare.hh"
#include "FaceTriangles.hh"
#include "GeometryRenderer.hh"

class SeenFaces {
  struct Triangle { double p[3][3], color[3][3]; int face; };
  std::vector<Triangle> triangles;   // as the camera has them: x to the right, y up, z to the back
  double across, up, nearest;
  int w, h;
public:
  struct Hit { double depth; int face; double color[3]; };

  // The colors are those of the lighted renderer
  SeenFaces(DLFLObject& model, const PerspCamera& camera, int viewWidth, int viewHeight, QSize picture) : w(picture.width()), h(picture.height()) {
    double view[4][4], proj[4][4];
    camera.getMatrices(viewWidth, viewHeight, view, proj);
    across = proj[0][0]; up = proj[1][1];
    nearest = proj[2][3]/(proj[2][2] - 1);
    const GeometryRenderer& gr = *GeometryRenderer::instance();
    const auto& m = model.tr.transform;
    DLFLFacePtrArray faces;
    model.getFaces(faces);
    int number = 0;
    for ( DLFLFacePtr f : faces ) {
      DLFLFaceVertexPtrArray corners;
      f->getCorners(corners);
      std::vector<Vector3d> places;
      for ( DLFLFaceVertexPtr c : corners ) places.push_back(c->vertex->coords);
      std::vector<int> split;
      splitFace(places, split);
      for ( size_t i = 0; i + 2 < split.size(); i += 3 ) {
        Triangle t;
        t.face = number;
        for ( int k = 0; k < 3; k++ ) {
          const DLFLFaceVertexPtr c = corners[split[i + k]];
          const Vector3d q = c->vertex->coords;
          double p[3];
          for ( int r = 0; r < 3; r++ ) p[r] = m[r][0]*q[0] + m[r][1]*q[1] + m[r][2]*q[2] + m[r][3];
          for ( int r = 0; r < 3; r++ ) {
            t.p[k][r] = view[r][0]*p[0] + view[r][1]*p[1] + view[r][2]*p[2] + view[r][3];
            t.color[k][r] = 255*qBound(0.0, c->color.color[r]*(gr.useMaterial ? gr.renderColor[r] : 1.0), 1.0);
          }
        }
        triangles.push_back(t);
      }
      number++;
    }
  }

  // The front sides of the faces behind the middle of this pixel, the nearest one first
  std::vector<Hit> at(int x, int y) const {
    const double d[3] = { (2*(x + 0.5)/w - 1)/across, (1 - 2*(y + 0.5)/h)/up, -1 };
    const auto cross = [](const double *a, const double *b, double *c) {
      c[0] = a[1]*b[2] - a[2]*b[1]; c[1] = a[2]*b[0] - a[0]*b[2]; c[2] = a[0]*b[1] - a[1]*b[0];
    };
    const auto dot = [](const double *a, const double *b) { return a[0]*b[0] + a[1]*b[1] + a[2]*b[2]; };
    std::vector<Hit> hits;
    for ( const Triangle& t : triangles ) {
      double e1[3], e2[3], p[3], q[3], s[3];
      for ( int r = 0; r < 3; r++ ) { e1[r] = t.p[1][r] - t.p[0][r]; e2[r] = t.p[2][r] - t.p[0][r]; s[r] = -t.p[0][r]; }
      cross(d, e2, p);
      const double det = dot(e1, p); // above 0 for the front side
      if ( det <= 1e-14 ) continue;
      const double u = dot(s, p)/det;
      if ( u < 0 || u > 1 ) continue;
      cross(s, e1, q);
      const double v = dot(d, q)/det;
      if ( v < 0 || u + v > 1 ) continue;
      const double depth = dot(e2, q)/det;
      if ( depth < nearest ) continue;
      Hit hit = { depth, t.face, { 0, 0, 0 } };
      for ( int c = 0; c < 3; c++ ) hit.color[c] = (1 - u - v)*t.color[0][c] + u*t.color[1][c] + v*t.color[2][c];
      hits.push_back(hit);
    }
    std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.depth < b.depth; });
    return hits;
  }

  // The number of the face that is seen at each pixel, row by row, or -1. As at(), but only
  // where a face can be: so it is fast enough for a whole picture. When the model is inside
  // out, the back sides are seen.
  std::vector<int> inFront() const {
    std::vector<int> face(size_t(w)*h, -1);
    std::vector<double> depth(size_t(w)*h, 1e30);
    const double side = DLFLRenderer::isReversed() ? -1 : 1;
    for ( const Triangle& t : triangles ) {
      int x0 = 0, x1 = w - 1, y0 = 0, y1 = h - 1;
      double low[2] = { 1e30, 1e30 }, high[2] = { -1e30, -1e30 };
      bool allInFront = true;
      for ( const double *p : { t.p[0], t.p[1], t.p[2] } ) {
        if ( -p[2] < nearest ) { allInFront = false; break; }
        const double s[2] = { (across*p[0]/-p[2] + 1)/2*w, (1 - up*p[1]/-p[2])/2*h };
        for ( int i = 0; i < 2; i++ ) { low[i] = std::min(low[i], s[i]); high[i] = std::max(high[i], s[i]); }
      }
      if ( allInFront ) {
        x0 = int(qBound(0.0, low[0] - 1, double(w))); x1 = int(qBound(-1.0, high[0] + 1, w - 1.0));
        y0 = int(qBound(0.0, low[1] - 1, double(h))); y1 = int(qBound(-1.0, high[1] + 1, h - 1.0));
      }
      // The ray through a pixel is d = (x, y, -1), and the triangle is hit where the three
      // volumes that d has with its sides have the same sign
      double n[3][3];
      for ( int k = 0; k < 3; k++ ) {
        const double *a = t.p[(k + 1) % 3], *b = t.p[(k + 2) % 3];
        n[k][0] = a[1]*b[2] - a[2]*b[1]; n[k][1] = a[2]*b[0] - a[0]*b[2]; n[k][2] = a[0]*b[1] - a[1]*b[0];
      }
      for ( int y = y0; y <= y1; y++ )
        for ( int x = x0; x <= x1; x++ ) {
          const double dx = (2*(x + 0.5)/w - 1)/across, dy = (1 - 2*(y + 0.5)/h)/up;
          double part[3];
          for ( int k = 0; k < 3; k++ ) part[k] = -side*(n[k][0]*dx + n[k][1]*dy - n[k][2]);
          const double sum = part[0] + part[1] + part[2];
          if ( sum <= 1e-14 || part[0] < 0 || part[1] < 0 || part[2] < 0 ) continue;
          const double here = -(part[0]*t.p[0][2] + part[1]*t.p[1][2] + part[2]*t.p[2][2])/sum;
          const size_t i = size_t(y)*w + x;
          if ( here < nearest || here >= depth[i] ) continue;
          depth[i] = here;
          face[i] = t.face;
        }
    }
    return face;
  }

  static bool shows(QRgb pixel, const Hit& hit) {
    return std::abs(qRed(pixel) - hit.color[0]) <= rounding && std::abs(qGreen(pixel) - hit.color[1]) <= rounding && std::abs(qBlue(pixel) - hit.color[2]) <= rounding;
  }
};

// The first picture with its holes filled from the second one. A hole is where the second
// shows the face that is nearest there, and the first shows the background or a face
// behind it. Nothing else is changed: not where the second lacks a face.
inline QImage withoutHoles(const QImage& a, const QImage& b, const SeenFaces& seen, QRgb background, int *filled) {
  QImage result = a;
  *filled = 0;
  const int w = a.width(), h = a.height();
  const auto same = [](QRgb p, QRgb q) {
    return std::abs(qRed(p) - qRed(q)) <= rounding && std::abs(qGreen(p) - qGreen(q)) <= rounding && std::abs(qBlue(p) - qBlue(q)) <= rounding;
  };
  std::vector<char> hole(size_t(w)*h), right(size_t(w)*h);
  for ( int y = 0; y < h; y++ )
    for ( int x = 0; x < w; x++ ) {
      const QRgb p = a.pixel(x, y), q = b.pixel(x, y);
      if ( same(p, q) ) continue;
      const std::vector<SeenFaces::Hit> hits = seen.at(x, y);
      if ( hits.empty() || !SeenFaces::shows(q, hits[0]) ) continue;
      const size_t i = size_t(y)*w + x;
      right[i] = 1;
      hole[i] = same(p, background);
      for ( size_t k = 1; k < hits.size() && !hole[i]; k++ ) hole[i] = SeenFaces::shows(p, hits[k]);
    }
  for ( int y = 0; y < h; y++ )
    for ( int x = 0; x < w; x++ ) {
      const size_t i = size_t(y)*w + x;
      bool fill = hole[i];
      // An edge behind the face is seen through the hole too
      if ( !fill && right[i] )
        for ( int dy = -1; dy <= 1; dy++ )
          for ( int dx = -1; dx <= 1; dx++ )
            if ( x + dx >= 0 && x + dx < w && y + dy >= 0 && y + dy < h && hole[size_t(y + dy)*w + x + dx] ) fill = true;
      if ( fill ) { result.setPixel(x, y, b.pixel(x, y)); ++*filled; }
    }
  return result;
}

// The first picture with the edges that it hides behind their own face: where the second
// shows an edge, and the first the face that is nearest there. Nothing else is changed:
// not where the second lacks an edge.
inline QImage withHiddenEdges(const QImage& a, const QImage& b, const SeenFaces& seen, QRgb edge, int *filled) {
  QImage result = a;
  *filled = 0;
  for ( int y = 0; y < a.height(); y++ )
    for ( int x = 0; x < a.width(); x++ ) {
      const QRgb p = a.pixel(x, y), q = b.pixel(x, y);
      if ( (q & 0xffffff) != (edge & 0xffffff) || (p & 0xffffff) == (edge & 0xffffff) ) continue;
      const std::vector<SeenFaces::Hit> hits = seen.at(x, y);
      if ( hits.empty() || !SeenFaces::shows(p, hits[0]) ) continue;
      result.setPixel(x, y, q);
      ++*filled;
    }
  return result;
}

#endif
