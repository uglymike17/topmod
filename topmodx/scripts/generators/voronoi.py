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

from dlfl import createMesh, surface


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
    return surface(values, (n, n, n), cell, (-middle*cell, -middle*cell, -middle*cell), largest=True)


def make():
    # In a function: a variable called faces would take the place of the
    # command faces() in the script editor
    points, faces = voronoi()
    open_edges = createMesh(points, faces)
    print("Voronoi frame: %d points, %d faces, %d open edges" % (len(points), len(faces), open_edges))


make()
