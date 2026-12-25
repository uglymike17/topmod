/*
 * One closed surface around lines, each with its own thickness.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file Tubes.hh
 */

#ifndef _TUBES_HH_
#define _TUBES_HH_

#include "GridSurface.hh"

namespace Shapes {

  // A round bar with round ends. A line whose ends are the same point is a ball.
  struct Line {
    Vector3d start, end;
    double startRadius = 0, endRadius = 0;
  };

  // The surface around all of them together, on a grid with this distance
  // between its points. Where lines meet or cross there are no walls inside,
  // and hollows that they enclose are filled. Lines that don't touch give
  // several closed parts.
  // The corners between lines are filled with a rounding of the radius blend; 0
  // leaves them sharp. Lines that go on in the same direction don't get
  // thicker where they meet.
  // Gives what is wrong, such as a radius that is smaller than a cell of the
  // grid, and then no surface, or nothing.
  std::string tubes( const std::vector<Line>& lines, double cell, double blend, Surface& surface );

} // end namespace

#endif /* _TUBES_HH_ */
