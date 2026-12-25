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

from dlfl import createMesh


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

    points, faces = largest_part(*surface(values, n, crossing))
    return [[(p - (n - 1)/2)*cell for p in point] for point in points], faces


# From here on, the same in gyroid.py and voronoi.py: each script stands on its
# own, so that a copy of it works anywhere.

def loops_of_a_cell(inside):
    """The polygons that part the inside corners of a grid cell from the others.

    A corner is a number of 3 bits: x, y, z. Bit c of 'inside' stands for corner
    c. Each polygon is a list of cell edges, each edge a pair (corner, axis).
    """
    follows = {}
    for axis in range(3):
        u, v = 1 << (axis + 1) % 3, 1 << (axis + 2) % 3
        for side in (0, 1 << axis):
            # The corners of this side of the cell, counterclockwise from outside
            ring = [side, side | u, side | u | v, side | v]
            if not side:
                ring.reverse()
            # Every run of inside corners is cut off from the rest. The cell on
            # the other side of these 4 corners does the same, so that the two
            # fit together: no holes, and no edge with more than 2 faces.
            for i in range(4):
                a, b = ring[i - 1], ring[i]
                if inside >> a & 1 or not inside >> b & 1:
                    continue
                k = i
                while inside >> ring[(k + 1) % 4] & 1:
                    k += 1
                c, d = ring[k % 4], ring[(k + 1) % 4]
                follows[edge_between(a, b)] = edge_between(c, d)
    loops = []
    while follows:
        start, at = follows.popitem()
        loop = [start]
        while at != start:
            loop.append(at)
            at = follows.pop(at)
        loops.append(loop)
    return loops


def edge_between(a, b):
    return min(a, b), {1: 0, 2: 1, 4: 2}[a ^ b]


def surface(values, n, crossing):
    """The closed surface around the grid points with a negative value.

    'values' holds n*n*n numbers, x first; those on the outside of the grid must
    be positive. crossing(i, axis) gives how far, from 0 to 1, the surface is on
    the way from grid point i to the next one along the axis. Returns the points,
    in units of the grid, and the faces, which look outwards.
    """
    corner = [(c & 1) + (c >> 1 & 1)*n + (c >> 2)*n*n for c in range(8)]
    # The polygons of each kind of cell, with the edges as 3*(grid point) + axis
    table = [[[3*corner[c] + axis for c, axis in loop] for loop in loops_of_a_cell(kind)]
             for kind in range(256)]
    inside = bytearray(value < 0 for value in values)
    numbers, points, faces = {}, [], []
    for z in range(n - 1):
        for y in range(n - 1):
            row = (z*n + y)*n
            for i in range(row, row + n - 1):
                kind = (inside[i] | inside[i + 1] << 1 | inside[i + n] << 2 | inside[i + n + 1] << 3
                        | inside[i + n*n] << 4 | inside[i + n*n + 1] << 5
                        | inside[i + n*n + n] << 6 | inside[i + n*n + n + 1] << 7)
                for loop in table[kind]:
                    face = []
                    for edge in loop:
                        edge += 3*i
                        number = numbers.get(edge)
                        if number is None:
                            number = numbers[edge] = len(points)
                            at, axis = divmod(edge, 3)
                            point = [at % n, at // n % n, at // (n*n)]
                            # Not quite up to the grid point, where faces
                            # would shrink to nothing
                            point[axis] += min(max(crossing(at, axis), 0.05), 0.95)
                            points.append(point)
                        face.append(number)
                    faces.append(face)
    return points, faces


def largest_part(points, faces):
    """Leaves out all parts but the one with the most faces."""
    part = list(range(len(points)))

    def find(p):
        while part[p] != p:
            part[p] = part[part[p]]
            p = part[p]
        return p

    for face in faces:
        first = find(face[0])
        for p in face[1:]:
            part[find(p)] = first
    sizes = {}
    for face in faces:
        name = find(face[0])
        sizes[name] = sizes.get(name, 0) + 1
    largest = max(sizes, key=sizes.get)
    numbers, kept = {}, []
    for p, point in enumerate(points):
        if find(p) == largest:
            numbers[p] = len(kept)
            kept.append(point)
    return kept, [[numbers[p] for p in face] for face in faces if find(face[0]) == largest]


def make():
    # In a function: a variable called faces would take the place of the
    # command faces() in the script editor
    points, faces = gyroid()
    open_edges = createMesh(points, faces)
    print("Gyroid: %d points, %d faces, %d open edges" % (len(points), len(faces), open_edges))


make()
