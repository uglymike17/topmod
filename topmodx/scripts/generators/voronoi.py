# A Voronoi frame inside a cube, closed all around: random points share the
# cube among them, each one the part that is nearest to it, and round bars run
# along the edges of these parts.
#
# Run it from the Generators menu, or with Script > Execute File. It replaces
# the model; Edit > Undo brings the old one back.
#
# This file is part of TopMod27, free software under the GNU General Public
# License, version 2: see COPYING.

SIZE = 2.0           # the width of the cube
CELLS = 16           # how many points share the cube
RADIUS = 0.055       # of the bars, in the units of SIZE
SEED = 1             # another number gives another frame
RESOLUTION = 56      # grid cells across the width: more is finer, and slower

from math import atan2, ceil, floor, sqrt
from random import Random

from dlfl import createMesh


def clipped(faces, normal, distance):
    """What is left of a convex body where normal*p <= distance.

    The body is a list of polygons, each a list of points.
    """
    kept, cut = [], []
    for face in faces:
        heights = [sum(a*b for a, b in zip(normal, p)) - distance for p in face]
        polygon = []
        for i, q in enumerate(face):
            p, hp, hq = face[i - 1], heights[i - 1], heights[i]
            if (hp <= 0) != (hq <= 0):
                t = hp/(hp - hq)
                r = tuple(a + t*(b - a) for a, b in zip(p, q))
                polygon.append(r)
                cut.append(r)
            if hq <= 0:
                polygon.append(q)
        if len(polygon) >= 3:
            kept.append(polygon)
    if len(cut) >= 3:
        # A new face closes the cut: its corners in order around their middle
        middle = [sum(p[k] for p in cut)/len(cut) for k in range(3)]
        flat = min(range(3), key=lambda k: abs(normal[k]))
        u = cross(normal, [k == flat for k in range(3)])
        v = cross(normal, u)

        def angle(p):
            d = [a - b for a, b in zip(p, middle)]
            return atan2(sum(a*b for a, b in zip(d, v)), sum(a*b for a, b in zip(d, u))*length(normal))
        cap = []
        for p in sorted(cut, key=angle):
            if not cap or max(abs(a - b) for a, b in zip(p, cap[-1])) > 1e-9*SIZE:
                cap.append(p)
        if len(cap) >= 3:
            kept.append(cap)
    return kept


def cross(a, b):
    return [a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0]]


def length(a):
    return sqrt(sum(x*x for x in a))


def frame_edges(half):
    """The edges of the Voronoi cells in a cube from -half to half."""
    random = Random(SEED)
    seeds = [tuple((2*random.random() - 1)*half for _ in range(3)) for _ in range(CELLS)]
    cube = []
    for axis in range(3):
        for side in (-half, half):
            face = []
            for u, v in ((-half, -half), (half, -half), (half, half), (-half, half)):
                p = [side]*3
                p[(axis + 1) % 3], p[(axis + 2) % 3] = u, v
                face.append(tuple(p))
            cube.append(face)
    edges = {}
    for a in seeds:
        body = cube
        for b in seeds:
            if b != a:
                body = clipped(body, [q - p for p, q in zip(a, b)], sum(q*q - p*p for p, q in zip(a, b))/2)
        for face in body:
            for i, q in enumerate(face):
                # The same edge comes from each cell around it
                name = tuple(sorted(tuple(round(c/SIZE*1e6) for c in p) for p in (face[i - 1], q)))
                if name[0] != name[1]:
                    edges.setdefault(name, (face[i - 1], q))
    return list(edges.values())


def voronoi():
    if not (SIZE > 0 and CELLS >= 1 and RADIUS > 0 and RESOLUTION >= 4):
        raise ValueError("SIZE and RADIUS must be more than 0, CELLS at least 1 and RESOLUTION at least 4")
    cell = SIZE/RESOLUTION
    if RADIUS < cell:
        raise ValueError("The bars are too thin for this grid: use a RADIUS of at least %.3g, or a higher RESOLUTION" % cell)
    if RADIUS > SIZE/4:
        raise ValueError("The bars are too thick for the cube: use a RADIUS of at most %.3g" % (SIZE/4))

    # The distance of each grid point to the nearest edge, less the radius. Only
    # points close to an edge count. The bars just touch the sides of the cube,
    # and there is one layer of grid points around it.
    n = RESOLUTION + 2
    middle = (n - 1)/2
    far = (RADIUS + 2*cell)/cell
    nearest = [far*far]*(n*n*n)
    for a, b in frame_edges(SIZE/2 - RADIUS):
        a, b = [p/cell + middle for p in a], [p/cell + middle for p in b]
        d = [q - p for p, q in zip(a, b)]
        dd = sum(x*x for x in d)
        low = [max(0, ceil(min(p, q) - far)) for p, q in zip(a, b)]
        high = [min(n - 1, floor(max(p, q) + far)) for p, q in zip(a, b)]
        for z in range(low[2], high[2] + 1):
            pz = z - a[2]
            for y in range(low[1], high[1] + 1):
                py = y - a[1]
                # Along x, the points within reach of the line are a stretch
                yz = py*d[1] + pz*d[2]
                start, stop = low[0], high[0]
                if dd - d[0]*d[0] > 1e-9*dd:
                    # |p|^2 - (p*d)^2/dd <= far^2, a quadratic in px
                    qa = 1 - d[0]*d[0]/dd
                    qb = -d[0]*yz/dd
                    qc = py*py + pz*pz - yz*yz/dd - far*far
                    root = qb*qb - qa*qc
                    if root < 0:
                        continue
                    root = sqrt(root)
                    start = max(start, ceil(a[0] + (-qb - root)/qa))
                    stop = min(stop, floor(a[0] + (-qb + root)/qa))
                row = (z*n + y)*n
                for x in range(start, stop + 1):
                    px = x - a[0]
                    t = (px*d[0] + yz)/dd
                    t = 0.0 if t < 0 else 1.0 if t > 1 else t
                    ex, ey, ez = px - t*d[0], py - t*d[1], pz - t*d[2]
                    distance = ex*ex + ey*ey + ez*ez
                    if distance < nearest[row + x]:
                        nearest[row + x] = distance
    radius = RADIUS/cell
    values = [sqrt(distance) - radius for distance in nearest]
    step = (1, n, n*n)

    def crossing(i, axis):
        a, b = values[i], values[i + step[axis]]
        return a/(a - b)

    points, faces = largest_part(*surface(values, n, crossing))
    return [[(p - middle)*cell for p in point] for point in points], faces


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
    points, faces = voronoi()
    open_edges = createMesh(points, faces)
    print("Voronoi frame: %d points, %d faces, %d open edges" % (len(points), len(faces), open_edges))


make()
