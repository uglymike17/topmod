/*
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2 or later: see COPYING.
 */

#include "DLFLPicture.hh"

#include <algorithm>
#include <cmath>

namespace DLFL {

  namespace {

    // The average of equal numbers, which the subdivisions make, can be a bit off
    const double sameCoordinate = 1e-6;

    // Area and direction of a face, by Newell's method: also if it isn't flat
    Vector3d areaOf(const Vector3dArray& corners, const Vector3d& middle) {
      Vector3d area;
      for ( size_t i = 0; i < corners.size(); i++ ) area += (corners[i] - middle) % (corners[(i + 1) % corners.size()] - middle);
      return area;
    }

    Vector3d middleOf(const Vector3dArray& corners) {
      Vector3d middle;
      for ( const Vector3d& p : corners ) middle += p;
      return middle/double(corners.size());
    }

    // From 0 to 1; the middle if there is no room
    double part(double value, double low, double high) {
      return high - low > 1e-12*(std::fabs(low) + std::fabs(high)) ? std::min(1.0, std::max(0.0, (value - low)/(high - low))) : 0.5;
    }

    // The corners of a face that have a vertex
    void cornersOf(DLFLFacePtr face, DLFLFaceVertexPtrArray& corners, Vector3dArray& places) {
      face->getCorners(corners);
      corners.erase(std::remove_if(corners.begin(), corners.end(), [](DLFLFaceVertexPtr c) { return c->vertex == NULL; }), corners.end());
      places.clear();
      for ( DLFLFaceVertexPtr c : corners ) places.push_back(c->vertex->coords);
    }

  }

  bool hasTextureCoordinates(const DLFLObject& object) {
    const DLFLFaceVertex *first = NULL;
    for ( DLFLFacePtr face : object.getFaceList() ) {
      const DLFLFaceVertexPtr head = face->front();
      if ( !head ) continue;
      DLFLFaceVertexPtr corner = head;
      do {
        if ( !first ) first = corner;
        for ( int k = 0; k < 2; k++ )
          if ( std::fabs(corner->texcoord[k] - first->texcoord[k]) > sameCoordinate ) return true;
        corner = corner->next();
      } while ( corner != head );
    }
    return false;
  }

  void wholePicture(const Vector3dArray& corners, Vector2dArray& places) {
    const size_t n = corners.size();
    places.assign(n, Vector2d(0.5, 0.5));
    if ( n < 2 ) return;
    const Vector3d middle = middleOf(corners);
    double size = 0;
    for ( const Vector3d& p : corners ) size = std::max(size, norm(p - middle));
    if ( !(size > 0) || !std::isfinite(size) ) return;

    Vector3d right, up;
    const Vector3d area = areaOf(corners, middle);
    const double large = norm(area);
    if ( large > 1e-10*size*size ) {
      const Vector3d front = area/large;
      // A level face can be off by a bit, which must not turn the picture
      up = std::fabs(front[1]) > 1 - 1e-6 ? Vector3d(0, 0, front[1] > 0 ? -1 : 1) : Vector3d(0, 1, 0);
      right = normalized(up % front);
      up = front % right;
    }
    else {
      // A line, or a face without area: along its longest way
      for ( const Vector3d& p : corners ) if ( norm(p - corners[0]) > norm(right) ) right = p - corners[0];
      right = normalized(right);
      if ( right[0] < -1e-6 || (right[0] < 1e-6 && right[1] < 0) ) right = -right;
    }

    std::vector<double> x(n), y(n);
    for ( size_t i = 0; i < n; i++ ) { x[i] = (corners[i] - middle)*right; y[i] = (corners[i] - middle)*up; }
    if ( n == 4 ) {
      // The corner at the bottom left is the one with which all four are nearest to
      // those of the picture. A square that stands on a corner has two that are as
      // good: a small turn chooses always the same one.
      static const double square[4][2] = { { 0, 0 }, { 1, 0 }, { 1, 1 }, { 0, 1 } };
      const double turn = 1e-4;
      size_t best = 0;
      double most = 0;
      for ( size_t first = 0; first < 4; first++ ) {
        double sum = 0;
        for ( size_t k = 0; k < 4; k++ ) {
          const size_t i = (first + k) % 4;
          sum += (x[i] - turn*y[i])*(square[k][0] - 0.5) + (y[i] + turn*x[i])*(square[k][1] - 0.5);
        }
        if ( first == 0 || sum > most ) { most = sum; best = first; }
      }
      for ( size_t k = 0; k < 4; k++ ) places[(best + k) % 4] = Vector2d(square[k][0], square[k][1]);
      return;
    }
    const auto across = std::minmax_element(x.begin(), x.end()), high = std::minmax_element(y.begin(), y.end());
    const double left = *across.first, width = *across.second - left, bottom = *high.first, height = *high.second - bottom;
    for ( size_t i = 0; i < n; i++ )
      places[i] = Vector2d(width > 1e-9*size ? (x[i] - left)/width : 0.5, height > 1e-9*size ? (y[i] - bottom)/height : 0.5);
  }

  void assignWholePictures(DLFLObject& object) {
    DLFLFaceVertexPtrArray corners;
    Vector3dArray points;
    Vector2dArray places;
    for ( DLFLFacePtr face : object.getFaceList() ) {
      cornersOf(face, corners, points);
      wholePicture(points, places);
      for ( size_t i = 0; i < corners.size(); i++ ) corners[i]->texcoord = places[i];
    }
  }

  void assignPictureAround(DLFLObject& object) {
    if ( object.getVertexList().empty() ) return;
    Vector3d low = object.getVertexList().front()->coords, high = low;
    for ( DLFLVertexPtr v : object.getVertexList() )
      for ( int k = 0; k < 3; k++ ) { low[k] = std::min(low[k], v->coords[k]); high[k] = std::max(high[k], v->coords[k]); }
    DLFLFaceVertexPtrArray corners;
    Vector3dArray points;
    for ( DLFLFacePtr face : object.getFaceList() ) {
      cornersOf(face, corners, points);
      if ( corners.empty() ) continue;
      const Vector3d area = areaOf(points, middleOf(points));
      // Where two sides are as good, rounding must not choose: front and back go
      // first, then right and left
      int side = 2;
      for ( int k : { 0, 1 } ) if ( std::fabs(area[k]) > std::fabs(area[side])*(1 + 1e-6) ) side = k;
      const bool behind = area[side] < 0;
      const int across = side == 0 ? 2 : 0, up = side == 1 ? 2 : 1;
      // As the sides of a cube have it in wholePicture()
      const bool mirrorAcross = side == 0 ? !behind : side == 2 && behind, mirrorUp = side == 1 && !behind;
      for ( size_t i = 0; i < corners.size(); i++ ) {
        const double u = part(points[i][across], low[across], high[across]), v = part(points[i][up], low[up], high[up]);
        corners[i]->texcoord = Vector2d(mirrorAcross ? 1 - u : u, mirrorUp ? 1 - v : v);
      }
    }
  }

}
