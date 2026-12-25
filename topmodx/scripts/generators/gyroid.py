# A gyroid shell inside a cube or a ball, closed all around: a surface that
# parts space into two winding channels, given a thickness.
#
# Run it from the Generators menu, or with Script > Execute File. It replaces
# the model; Edit > Undo brings the old one back.
#
# This file is part of TopMod27, free software under the GNU General Public
# License, version 2: see COPYING.

SHAPE = "cube"       # "cube" or "ball"
SIZE = 2.0           # the width of the cube or ball
PERIODS = 2.0        # how often the pattern repeats across the width
THICKNESS = 0.12     # of the shell, in the units of SIZE
RESOLUTION = 44      # grid cells across the width: more is finer, and slower

from math import cos, pi, sin, sqrt

from dlfl import createMesh, surface


def gyroid():
    if SHAPE not in ("cube", "ball"):
        raise ValueError('SHAPE must be "cube" or "ball"')
    if not (SIZE > 0 and PERIODS > 0 and THICKNESS > 0 and RESOLUTION >= 4):
        raise ValueError("SIZE, PERIODS and THICKNESS must be more than 0, and RESOLUTION at least 4")
    cell = SIZE/RESOLUTION
    if THICKNESS < 1.5*cell:
        raise ValueError("The shell is too thin for this grid: use a THICKNESS of at least %.3g, or a higher RESOLUTION" % (1.5*cell))

    # The sides of the cube are halfway between two grid points, with one layer
    # of points around it
    n = RESOLUTION + 2
    place = [(i - (n - 1)/2)*cell for i in range(n)]
    turn = 2*pi*PERIODS/SIZE
    sines, cosines = [sin(turn*p) for p in place], [cos(turn*p) for p in place]
    half = SIZE/2

    def field(x, y, z, sx, cx, sy, cy, sz, cz):
        # The distance to the surface in the middle of the shell, near enough:
        # the value of the gyroid divided by how steep it is there
        value = sx*cy + sy*cz + sz*cx
        gx, gy, gz = cx*cy - sz*sx, cy*cz - sx*sy, cz*cx - sy*sz
        shell = abs(value)/(turn*sqrt(gx*gx + gy*gy + gz*gz + 0.05)) - THICKNESS/2
        if SHAPE == "cube":
            return max(shell, abs(x) - half, abs(y) - half, abs(z) - half)
        return max(shell, sqrt(x*x + y*y + z*z) - half)

    axis_values = list(zip(place, sines, cosines))
    values = [field(x, y, z, sx, cx, sy, cy, sz, cz)
              for z, sz, cz in axis_values for y, sy, cy in axis_values for x, sx, cx in axis_values]

    def crossing(i, axis):
        # Halves the way between the two grid points again and again
        point = [place[i % n], place[i // n % n], place[i // (n*n)]]
        start, starts_inside = point[axis], values[i] < 0
        low, high = 0.0, 1.0
        for _ in range(10):
            middle = (low + high)/2
            point[axis] = start + middle*cell
            x, y, z = point
            if (field(x, y, z, sin(turn*x), cos(turn*x), sin(turn*y), cos(turn*y), sin(turn*z), cos(turn*z)) < 0) == starts_inside:
                low = middle
            else:
                high = middle
        return (low + high)/2

    return surface(values, (n, n, n), cell, (place[0], place[0], place[0]), largest=True, crossing=crossing)


def make():
    # In a function: a variable called faces would take the place of the
    # command faces() in the script editor
    points, faces = gyroid()
    open_edges = createMesh(points, faces)
    print("Gyroid: %d points, %d faces, %d open edges" % (len(points), len(faces), open_edges))


make()
