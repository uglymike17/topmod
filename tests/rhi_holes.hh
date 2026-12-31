// What the first of two pictures leaves out: for rhi_tests.cc, on a Mac whose OpenGL is
// Apple's software. That leaves out pieces of faces that the near plane or the border of
// the view cuts, and of the edges on them.
//
// It calculates from the model what is seen at a pixel, without any graphics API.

#ifndef RHI_HOLES_HH
#define RHI_HOLES_HH

#include "drawing_compare.hh"
#include "DrawingShapes.hh"
#include "FaceTriangles.hh"
#include "GeometryRenderer.hh"

class SeenFaces {
  struct Triangle { double p[3][3], color[3][3]; int face; };
  std::vector<Triangle> triangles;   // as the camera has them: x to the right, y up, z to the back
  double across, up, nearest;
  int w, h;
public:
  struct Hit { double depth; int face; double color[3]; double plane[3]; };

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
      if ( u < -1e-9 || u > 1 + 1e-9 ) continue; // the border belongs to both faces
      cross(s, e1, q);
      const double v = dot(d, q)/det;
      if ( v < -1e-9 || u + v > 1 + 1e-9 ) continue;
      const double depth = dot(e2, q)/det;
      if ( depth < nearest ) continue;
      Hit hit = { depth, t.face, { 0, 0, 0 }, { 0, 0, 0 } };
      // All points p of its plane have plane*p = 1
      cross(e1, e2, hit.plane);
      const double off = dot(hit.plane, t.p[0]);
      for ( int r = 0; r < 3; r++ ) hit.plane[r] /= off;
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

  // 1/depth of that plane, at a place in the picture. It is even over a plane.
  double nearness(const Hit& hit, double x, double y) const {
    return hit.plane[0]*(2*x/w - 1)/across + hit.plane[1]*(1 - 2*y/h)/up - hit.plane[2];
  }

  static bool shows(QRgb pixel, const Hit& hit) {
    return std::abs(qRed(pixel) - hit.color[0]) <= rounding && std::abs(qGreen(pixel) - hit.color[1]) <= rounding && std::abs(qBlue(pixel) - hit.color[2]) <= rounding;
  }
};

// The lines and points of the model that a picture shows, and how near they are: without
// the axes, and not for the curved patches
class SeenLines {
  // As SeenFaces has them. The drawings bring them so much forward, of the whole depth.
  struct Piece { double from[3], to[3], half, forward; };
  std::vector<Piece> pieces;
  double across, up, nearest;
  int w, h;
  double view[4][4];
  void add(const DLFLObject& model, const Vector3d& from, const Vector3d& to, double width, double forward) {
    const auto& m = model.tr.transform;
    Piece piece;
    piece.half = std::max(width, 1.0)/2;
    piece.forward = forward/nearest;
    int i = 0;
    for ( const Vector3d& q : { from, to } ) {
      double p[3];
      for ( int r = 0; r < 3; r++ ) p[r] = m[r][0]*q[0] + m[r][1]*q[1] + m[r][2]*q[2] + m[r][3];
      for ( int r = 0; r < 3; r++ ) (i ? piece.to : piece.from)[r] = view[r][0]*p[0] + view[r][1]*p[1] + view[r][2]*p[2] + view[r][3];
      i++;
    }
    // Only what is in front of the near plane
    const double a = -piece.from[2] - nearest, b = -piece.to[2] - nearest;
    if ( a <= 0 && b <= 0 ) return;
    if ( a < 0 || b < 0 )
      for ( int r = 0; r < 3; r++ ) {
        const double cut = piece.from[r] + a/(a - b)*(piece.to[r] - piece.from[r]);
        (a < 0 ? piece.from : piece.to)[r] = cut;
      }
    pieces.push_back(piece);
  }
public:
  SeenLines(const DLFLObject& model, const PerspCamera& camera, int viewWidth, int viewHeight, QSize picture, double vertexWidth, double edgeWidth)
    : w(picture.width()), h(picture.height()) {
    double proj[4][4];
    camera.getMatrices(viewWidth, viewHeight, view, proj);
    across = proj[0][0]; up = proj[1][1];
    nearest = proj[2][3]/(proj[2][2] - 1);
    const GeometryRenderer& gr = *GeometryRenderer::instance();
    const auto edge = [&](DLFLEdgePtr e, double width, double forward) {
      DLFLVertexPtr from, to;
      if ( drawing_data::endsOf(e, from, to) ) add(model, from->coords, to->coords, width, forward);
    };
    const auto point = [&](const Vector3d& p, double width, double forward) { add(model, p, p, width, forward); };
    const double ofEdges = 0.0005, ofPoints = 0.00075, ofChosen = 0.001;
    if ( gr.drawWireframe ) for ( DLFLEdgePtr e : model.getEdgeList() ) edge(e, DLFLRenderer::wireframeThickness(), ofEdges);
    if ( gr.drawSilhouette ) for ( DLFLEdgePtr e : model.getEdgeList() ) edge(e, DLFLRenderer::silhouetteThickness(), ofEdges);
    if ( gr.drawVertices ) for ( DLFLVertexPtr v : model.getVertexList() ) point(v->coords, DLFLRenderer::vertexThickness(), ofPoints);
    for ( DLFLFacePtr f : model.getFaceList() ) {
      const Vector3d middle = drawing_data::middleOf(f);
      if ( gr.drawFaceNormals ) add(model, middle, middle + f->getNormal()*DLFLRenderer::normalLength(), DLFLRenderer::normalThickness(), ofPoints);
      if ( gr.drawFaceCentroids ) point(middle, DLFLRenderer::faceCentroidThickness(), ofPoints);
    }
    for ( DLFLVertexPtr v : model.sel_vptr_array ) point(v->coords, vertexWidth, ofChosen);
    for ( DLFLEdgePtr e : model.sel_eptr_array ) edge(e, edgeWidth, ofChosen);
    for ( DLFLFaceVertexPtr c : model.sel_fvptr_array ) point(c->vertex->coords, vertexWidth, ofChosen);
  }
  // Whether one goes over this pixel, or right beside it, and isn't behind this face there
  bool at(int x, int y, const SeenFaces& seen, const SeenFaces::Hit *face) const {
    for ( const Piece& p : pieces ) {
      const double za = -p.from[2], zb = -p.to[2];
      const double ax = (across*p.from[0]/za + 1)/2*w, ay = (1 - up*p.from[1]/za)/2*h;
      const double bx = (across*p.to[0]/zb + 1)/2*w - ax, by = (1 - up*p.to[1]/zb)/2*h - ay;
      const double px = x + 0.5 - ax, py = y + 0.5 - ay, length = bx*bx + by*by;
      const double t = length > 0 ? qBound(0.0, (px*bx + py*by)/length, 1.0) : 0;
      if ( std::hypot(px - t*bx, py - t*by) > p.half*(length > 0 ? 1 : 1.5) + 1 ) continue; // a point can be a square
      if ( !face || (1 - t)/za + t/zb + p.forward >= seen.nearness(*face, ax + t*bx, ay + t*by) ) return true;
    }
    return false;
  }
};

// What the usual drawing leaves out of a picture, and QRhi has. Each is the usual picture
// and the one of QRhi, without anything of QPainter.
struct PicturesOfBoth {
  QImage usual, rhi;
  QImage usualFaces, rhiFaces;     // the same without lines, points and the selection
  QImage usualNumbers, rhiNumbers; // and those faces, each in a color of its own
};
struct LeftOut {
  std::vector<char> pixels;
  std::vector<char> ofFaces; // and where a face is missing behind a line that both have
  int holes = 0, lines = 0, thisTime = 0;
  // A picture with that filled from another one
  QImage filled(const QImage& usual, const QImage& rhi, bool onlyFaces = false) const {
    QImage result = usual;
    for ( int y = 0; y < usual.height(); y++ )
      for ( int x = 0; x < usual.width(); x++ ) if ( pixels[size_t(y)*usual.width() + x] || (onlyFaces && ofFaces[size_t(y)*usual.width() + x]) ) result.setPixel(x, y, rhi.pixel(x, y));
    return result;
  }
};
inline bool sameColor(QRgb p, QRgb q) {
  return std::abs(qRed(p) - qRed(q)) <= rounding && std::abs(qGreen(p) - qGreen(q)) <= rounding && std::abs(qBlue(p) - qBlue(q)) <= rounding;
}

// Where a face is missing in the first of these pictures with a color for each face: where the second shows the
// face that is nearest there, and the first shows the background or a face behind it. Not
// where the second lacks a face.
inline std::vector<char> holesOf(const QImage& a, const QImage& b, const SeenFaces& seen, QRgb background) {
  const int w = a.width(), h = a.height();
  std::vector<char> hole(size_t(w)*h), right(size_t(w)*h), all(size_t(w)*h);
  for ( int y = 0; y < h; y++ )
    for ( int x = 0; x < w; x++ ) {
      const QRgb p = a.pixel(x, y), q = b.pixel(x, y);
      if ( sameColor(p, q) ) continue;
      const std::vector<SeenFaces::Hit> hits = seen.at(x, y);
      // On the edge between two faces, both are the nearest
      size_t nearest = 0;
      bool shown = false;
      for ( ; nearest < hits.size() && hits[nearest].depth <= hits[0].depth*(1 + 1e-6); nearest++ ) shown |= SeenFaces::shows(q, hits[nearest]);
      if ( !shown ) continue;
      const size_t i = size_t(y)*w + x;
      right[i] = 1;
      hole[i] = sameColor(p, background);
      for ( size_t k = nearest; k < hits.size() && !hole[i]; k++ ) hole[i] = SeenFaces::shows(p, hits[k]);
    }
  for ( int y = 0; y < h; y++ )
    for ( int x = 0; x < w; x++ ) {
      const size_t i = size_t(y)*w + x;
      all[i] = hole[i];
      // At the border of two faces behind it, the picture can show the other one
      if ( !hole[i] && right[i] )
        for ( int dy = -1; dy <= 1; dy++ )
          for ( int dx = -1; dx <= 1; dx++ )
            if ( x + dx >= 0 && x + dx < w && y + dy >= 0 && y + dy < h && hole[size_t(y + dy)*w + x + dx] ) all[i] = 1;
    }
  return all;
}

// The holes are the same for every renderer, as they come from the places of the corners.
// So they are found in pictures with a color for each face, which tell the faces apart. Then
// a picture that differs there from what is behind the hole shows something in it.
//
// Lines and points are what differs from the pictures without them. One that QRhi has not,
// at a place where the model has one that is seen, is never left out here.
inline LeftOut leftOutByUsual(const PicturesOfBoth& p, const SeenFaces& seen, const SeenLines& lines, const std::vector<char>& chosenFaces, QRgb background) {
  const int w = p.usual.width(), h = p.usual.height();
  LeftOut left;
  left.pixels.resize(size_t(w)*h);
  left.ofFaces.resize(size_t(w)*h);
  const std::vector<char> holes = holesOf(p.usualNumbers, p.rhiNumbers, seen, background);
  const auto beside = [&](int x, int y, const QImage& with, const QImage& without) { // is a line
    for ( int dy = -1; dy <= 1; dy++ )
      for ( int dx = -1; dx <= 1; dx++ )
        if ( x + dx >= 0 && x + dx < w && y + dy >= 0 && y + dy < h && !sameColor(with.pixel(x + dx, y + dy), without.pixel(x + dx, y + dy)) ) return true;
    return false;
  };
  for ( int y = 0; y < h; y++ )
    for ( int x = 0; x < w; x++ ) {
      const size_t i = size_t(y)*w + x;
      if ( sameColor(p.usual.pixel(x, y), p.rhi.pixel(x, y)) ) { left.ofFaces[i] = holes[i]; continue; }
      const bool usual = !sameColor(p.usual.pixel(x, y), p.usualFaces.pixel(x, y)), rhi = !sameColor(p.rhi.pixel(x, y), p.rhiFaces.pixel(x, y));
      if ( !holes[i] && (usual || !rhi) ) continue;
      const std::vector<SeenFaces::Hit> hits = seen.at(x, y);
      const bool isThere = lines.at(x, y, seen, hits.empty() ? nullptr : &hits[0]);
      if ( holes[i] ) {
        if ( sameColor(p.rhiFaces.pixel(x, y), background) ) continue; // QRhi has no face there
        // A line behind the face is seen through the hole. One that is in front of it must
        // be in both, but beside a line of QRhi it can be another one behind the face.
        if ( rhi && !usual && !isThere && !chosenFaces[size_t(hits[0].face)] ) continue;
        if ( usual && !rhi && (chosenFaces[size_t(hits[0].face)] || (isThere && !beside(x, y, p.rhi, p.rhiFaces))) ) continue;
        left.holes++;
      }
      else {
        // A line that the usual drawing hides behind the face that it lies on. If that has
        // one right beside it, the one of QRhi is only further to the side, or wider.
        if ( !isThere || beside(x, y, p.usual, p.usualFaces) ) continue;
        left.lines++;
      }
      left.pixels[i] = 1;
    }
  return left;
}

// Apple's software OpenGL doesn't leave out the same each time that it draws a scene: a
// triangle can be missing in a picture, the first one here, and be there in the next one.
// That is where the usual drawing, drawn again, shows what QRhi shows (with a texture, the
// same face), and the model has that face in front. The second picture is the one of QRhi:
// where that isn't the same when it is drawn again, or lacks the face, nothing is left out.
inline void leftOutThisTime(LeftOut& left, const QImage& usual, const QImage& rhi, const PicturesOfBoth& again, const SeenFaces& seen, bool texture) {
  const int w = usual.width(), h = usual.height();
  for ( int y = 0; y < h; y++ )
    for ( int x = 0; x < w; x++ ) {
      const size_t i = size_t(y)*w + x;
      const auto same = [&](const QImage& a, const QImage& b) { return sameColor(a.pixel(x, y), b.pixel(x, y)); };
      if ( left.pixels[i] || same(usual, rhi) || same(usual, again.usual) || !same(rhi, again.rhi) ) continue;
      if ( !(texture || same(again.usual, again.rhi)) || !same(again.usualNumbers, again.rhiNumbers) ) continue;
      const std::vector<SeenFaces::Hit> hits = seen.at(x, y);
      if ( hits.empty() || !SeenFaces::shows(again.rhiNumbers.pixel(x, y), hits[0]) ) continue;
      left.pixels[i] = 1;
      left.thisTime++;
    }
}

#endif
