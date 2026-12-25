# A lattice of round bars inside a box: the same cell, repeated in three
# directions. The bars join smoothly and make one closed surface.
#
# Run it from the Generators menu, which shows its values, or with Script >
# Execute File. It replaces the model; Edit > Undo brings the old one back.
#
# This file is part of TopMod27, free software under the GNU General Public
# License, version 2: see COPYING.

GENERATOR = {
    "title": "Lattice",
    "group": "Structural",
    "help": "Bars inside a box, in a pattern that repeats in each direction.",
    "values": [
        {"name": "pattern", "label": "Pattern", "type": "choice",
         "choices": ["Cubic", "Body-centred", "Face-centred", "Octet", "Space frame"], "default": "Octet",
         "help": "Where the bars of a cell run: along its edges; from its middle to its corners; "
                 "across its sides; across its sides and between their middles; "
                 "or as in a roof, two square grids with sloping bars between them"},
        {"name": "x", "label": "Cells in x", "type": "whole number", "default": 3, "min": 1, "max": 10,
         "help": "How many cells side by side"},
        {"name": "y", "label": "Cells in y", "type": "whole number", "default": 3, "min": 1, "max": 10,
         "help": "How many cells on top of each other"},
        {"name": "z", "label": "Cells in z", "type": "whole number", "default": 3, "min": 1, "max": 10,
         "help": "How many cells behind each other"},
        {"name": "thickness", "label": "Bar thickness", "type": "number", "default": 0.18, "min": 0.05, "max": 0.5,
         "help": "Of a bar, as a part of the width of a cell"},
        {"name": "resolution", "label": "Resolution", "type": "whole number", "default": 14, "min": 8, "max": 40,
         "help": "Grid cells across one cell of the lattice: more is finer, and slower"},
    ],
}

import dlfl

WIDTH = 2.0  # of the box, along its longest side

# The corners of a cell are at 0 and 2, so that its middle and the middles of
# its sides have whole numbers too
CORNERS = [(x, y, z) for z in (0, 2) for y in (0, 2) for x in (0, 2)]
SIDES = [(0, 1, 1), (2, 1, 1), (1, 0, 1), (1, 2, 1), (1, 1, 0), (1, 1, 2)]


def apart(a, b):
    return sum((p - q)**2 for p, q in zip(a, b))


CUBIC = [(a, b) for a in CORNERS for b in CORNERS if a < b and apart(a, b) == 4]
BODY = [((1, 1, 1), a) for a in CORNERS]
FACE = [(a, b) for a in SIDES for b in CORNERS if apart(a, b) == 2]
PATTERNS = {
    "Cubic": CUBIC,
    "Body-centred": BODY,
    "Face-centred": FACE,
    "Octet": FACE + [(a, b) for a in SIDES for b in SIDES if a < b and apart(a, b) == 2],
    # Square grids at the bottom and the top of the cell, and one in the middle
    # that is half a cell further, whose bars go on to the next cells
    "Space frame": BODY + [(a, b) for a, b in CUBIC if a[1] == b[1]] + [((1, 1, 1), (3, 1, 1)), ((1, 1, 1), (1, 1, 3))],
}


def lattice(pattern, x, y, z, thickness, resolution):
    cells = (x, y, z)
    pitch = WIDTH/max(cells)
    radius, cell = thickness*pitch/2, pitch/resolution
    if radius < cell*(1 - 1e-9):
        raise ValueError("The bars are too thin for this grid: use a thickness of at least %.3g, or a higher resolution" % (2/resolution))

    if x*y*z*resolution**3 > 30e6:
        raise ValueError("That needs too fine a grid: use fewer cells, or a lower resolution")

    # The bars touch the sides of the box, and stay inside
    def place(node):
        return tuple((k/(2*n) - 0.5)*(n*pitch - 2*radius) for k, n in zip(node, cells))

    # Cells next to each other share bars
    bars = {}
    for i in range(x):
        for j in range(y):
            for k in range(z):
                for bar in PATTERNS[pattern]:
                    a, b = sorted((p + 2*i, q + 2*j, r + 2*k) for p, q, r in bar)
                    if all(p <= 2*n for p, n in zip(b, cells)):
                        bars[a, b] = (place(a), place(b), radius)
    return dlfl.tubes(list(bars.values()), cell)


def make():
    # In a function: a variable called faces would take the place of the
    # command faces() in the script editor
    points, faces = lattice(**dlfl.values(GENERATOR))
    open_edges = dlfl.createMesh(points, faces)
    print("Lattice: %d points, %d faces, %d open edges" % (len(points), len(faces), open_edges))


make()
