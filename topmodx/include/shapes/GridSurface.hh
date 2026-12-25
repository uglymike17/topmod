/*
 * The surface around part of a grid: from a number at each grid point to the
 * points and faces of a closed model, which DLFL::buildMesh() takes. For the
 * generators; the mesh itself knows nothing of it.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file GridSurface.hh
 */

#ifndef _GRID_SURFACE_HH_
#define _GRID_SURFACE_HH_

#include <DLFLBuild.hh>

#include <functional>
#include <string>
#include <vector>

namespace Shapes {

  struct Surface {
    DLFL::Vector3dArray points;
    DLFL::MeshFaceArray faces;
  };

  struct Grid {
    size_t nx = 0, ny = 0, nz = 0; // grid points in each direction
    std::vector<double> values;    // nx*ny*nz numbers, x first
    double cell = 1;               // the distance between two grid points
    Vector3d position;             // of the first grid point
  };

  // How far, from 0 to 1, the surface is on the way from a grid point to the
  // next one along an axis (0 to 2)
  typedef std::function<double(size_t point, int axis)> Crossing;

  // Which parts of the surface to keep, if it isn't all in one piece
  enum Parts {
    AllParts,
    OuterParts,  // not the walls of hollows inside
    LargestPart  // the one with the most faces
  };

  // The surface around the grid points with a negative number. It is closed,
  // its faces look outwards, and no edge has more than two of them. For that,
  // the numbers on the outside of the grid must not be negative. Without a
  // crossing, the surface is where the numbers would be 0 if they changed
  // evenly between two grid points.
  // Gives what is wrong with the grid, and then no surface, or nothing.
  std::string gridSurface( const Grid& grid, Surface& surface, Parts parts = AllParts, const Crossing& crossing = Crossing() );

} // end namespace

#endif /* _GRID_SURFACE_HH_ */
