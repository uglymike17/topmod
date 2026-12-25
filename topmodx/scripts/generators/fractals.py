# The Menger sponge and the Sierpinski tetrahedron as models of their own. The
# tools of the same names in the High Genus tool bar change the present model
# instead.
#
# Run it from the Generators menu, which shows its values, or with Script >
# Execute File. It replaces the model; Edit > Undo brings the old one back.
#
# This file is part of TopMod27, free software under the GNU General Public
# License, version 2: see COPYING.

GENERATOR = {
    "title": "Fractals",
    "group": "Mathematical",
    "help": "The Menger sponge up to level 3, with its outer faces only, and the Sierpinski tetrahedron up to level 6. "
            "The parts of the Sierpinski tetrahedron touch only in points, so they fall apart in a 3D print: "
            "\"Joined\" makes one solid piece.",
    "values": [
        {"name": "fractal", "label": "Fractal", "type": "choice",
         "choices": ["Menger sponge", "Sierpinski tetrahedron"], "default": "Menger sponge",
         "help": "Which one to make"},
        {"name": "level", "label": "Level", "type": "whole number", "default": 3, "min": 0, "max": 6,
         "help": "How often the parts are divided again: up to 3 for the sponge, up to 6 for the tetrahedron"},
        {"name": "joined", "label": "Joined", "type": "yes/no", "default": False,
         "help": "Joins the parts of the Sierpinski tetrahedron with small bridges into one solid piece, "
                 "for 3D printing. The sponge always is one piece."},
    ],
}

import dlfl

SIZE = 2.0     # the width of the cube around it
BRIDGE = 0.25  # where the bridges start, as a part of the edge of a small tetrahedron


def menger(level):
    n = 3**level

    def filled(x, y, z):
        if not (0 <= x < n and 0 <= y < n and 0 <= z < n):
            return False
        while x or y or z:
            if (x % 3 == 1) + (y % 3 == 1) + (z % 3 == 1) >= 2:
                return False
            x, y, z = x//3, y//3, z//3
        return True

    # The corners of each side of a small cube, counterclockwise from outside
    sides = []
    for axis in range(3):
        for up in (0, 1):
            ring = []
            for u, v in ((0, 0), (1, 0), (1, 1), (0, 1)):
                corner = [up]*3
                corner[(axis + 1) % 3], corner[(axis + 2) % 3] = u, v
                ring.append(tuple(corner))
            sides.append((tuple((k == axis)*(2*up - 1) for k in range(3)), ring if up else ring[::-1]))
    cubes = {(x, y, z) for x in range(n) for y in range(n) for z in range(n) if filled(x, y, z)}
    numbers, faces = {}, []
    for x, y, z in sorted(cubes):
        for (dx, dy, dz), ring in sides:
            # Only sides without another cube behind them
            if (x + dx, y + dy, z + dz) not in cubes:
                faces.append([numbers.setdefault((x + i, y + j, z + k), len(numbers)) for i, j, k in ring])
    return [tuple((c/n - 0.5)*SIZE for c in p) for p in numbers], faces


# The tetrahedron has every other corner of a cube. Seen from outside, the
# corners of its sides are counterclockwise; side k is the one without corner k.
CORNERS = [(-1, -1, -1), (1, 1, -1), (1, -1, 1), (-1, 1, 1)]
SIDES = [(1, 3, 2), (0, 2, 3), (0, 3, 1), (0, 1, 2)]


def sierpinski(level, joined):
    # Places are given by how much of each of the 4 corners is in them; n times
    # a corner is the corner itself
    n = 2**level
    parts = [(0, 0, 0, 0)]
    for k in range(level):
        parts = [tuple(p + (i == corner)*(n >> k + 1) for i, p in enumerate(part)) for part in parts for corner in range(4)]

    def moved(place, i, by=1):
        return tuple(p + (k == i)*by for k, p in enumerate(place))

    # Two small tetrahedrons touch in each corner, but for the 4 outer ones
    touching = {}
    for part in parts:
        for i in range(4):
            touching.setdefault(moved(part, i), []).append(i)

    numbers, faces = {}, []

    def number(place, i=0, j=0):
        # The place itself, or a point on the way from corner i to j
        if i != j:
            place = moved(moved(place, i, -BRIDGE), j, BRIDGE)
        return numbers.setdefault(place, len(numbers))

    for part in parts:
        for side in SIDES:
            face = []
            for k, i in enumerate(side):
                place = moved(part, i)
                if joined and len(touching[place]) == 2:
                    face += [number(place, i, side[k - 1]), number(place, i, side[(k + 1) % 3])]
                else:
                    face.append(number(place))
            faces.append(face)
    if joined:
        # Both tetrahedrons lose the corner in which they touch. Three sides
        # close the way from the one to the other: two run on in the plane of
        # a side that they have in common.
        for place, corners in touching.items():
            if len(corners) == 2:
                i, j = corners
                for k in range(4):
                    if k != i:
                        a, b = SIDES[k], SIDES[i if k == j else k]
                        p, q = a.index(i), b.index(j)
                        faces.append([number(place, i, a[(p + 1) % 3]), number(place, i, a[p - 1]),
                                      number(place, j, b[(q + 1) % 3]), number(place, j, b[q - 1])])
    return [tuple(sum(w*c[k] for w, c in zip(place, CORNERS))/n*SIZE/2 for k in range(3)) for place in numbers], faces


def make():
    # In a function: a variable called faces would take the place of the
    # command faces() in the script editor
    v = dlfl.values(GENERATOR)
    if v["fractal"] == "Menger sponge":
        if v["level"] > 3:
            raise ValueError("The Menger sponge goes up to level 3")
        points, faces = menger(v["level"])
    else:
        points, faces = sierpinski(v["level"], v["joined"])
    open_edges = dlfl.createMesh(points, faces)
    print("%s: %d points, %d faces, %d open edges" % (v["fractal"], len(points), len(faces), open_edges))


make()
