# Triply periodic minimal surfaces inside a cube or a ball, closed all around:
# surfaces that part space into two winding channels and repeat in all three
# directions. Either the surface gets a thickness, or one channel is filled.
#
# Run it from the Generators menu, which shows its values, or with Script >
# Execute File. It replaces the model; Edit > Undo brings the old one back.
#
# This file is part of TopMod27, free software under the GNU General Public
# License, version 2: see COPYING.

GENERATOR = {
    "title": "Minimal Surfaces",
    "group": "Mathematical",
    "help": "Surfaces that part space into two winding channels and repeat in all directions.",
    "values": [
        {"name": "surface", "label": "Surface", "type": "choice",
         "choices": ["Gyroid", "Schwarz P", "Diamond", "Neovius"], "default": "Gyroid",
         "help": "Which of the surfaces"},
        {"name": "style", "label": "Style", "type": "choice",
         "choices": ["Shell", "One side filled"], "default": "Shell",
         "help": "The surface with a thickness, or one of its two channels as a solid"},
        {"name": "inside", "label": "Inside", "type": "choice",
         "choices": ["Cube", "Ball"], "default": "Cube",
         "help": "What the surface is cut to"},
        {"name": "size", "label": "Size", "type": "number",
         "default": 2, "min": 0.5, "max": 10,
         "help": "The width of the cube or ball"},
        {"name": "periods", "label": "Periods", "type": "number",
         "default": 2, "min": 0.5, "max": 6,
         "help": "How often the pattern repeats across the width"},
        {"name": "thickness", "label": "Thickness", "type": "number",
         "default": 0.12, "min": 0.04, "max": 1,
         "help": "Of a shell, in the units of the size; not for a filled side"},
        {"name": "resolution", "label": "Resolution", "type": "whole number",
         "default": 44, "min": 10, "max": 90,
         "help": "Grid cells across the width: more is finer, and slower"},
    ],
}

from math import cos, pi, sin, sqrt

import dlfl


# The value of each surface's formula at a point, whose sines and cosines are
# given, and how it changes in each direction. The surface is where it is 0.

def gyroid(sx, cx, sy, cy, sz, cz):
    return sx*cy + sy*cz + sz*cx, cx*cy - sz*sx, cy*cz - sx*sy, cz*cx - sy*sz


def schwarz_p(sx, cx, sy, cy, sz, cz):
    return cx + cy + cz, -sx, -sy, -sz


def diamond(sx, cx, sy, cy, sz, cz):
    return (sx*(sy*sz + cy*cz) + cx*(sy*cz + cy*sz),
            cx*(sy*sz + cy*cz) - sx*(sy*cz + cy*sz),
            sx*(cy*sz - sy*cz) + cx*(cy*cz - sy*sz),
            sx*(sy*cz - cy*sz) + cx*(cy*cz - sy*sz))


def neovius(sx, cx, sy, cy, sz, cz):
    return (3*(cx + cy + cz) + 4*cx*cy*cz,
            -sx*(3 + 4*cy*cz), -sy*(3 + 4*cz*cx), -sz*(3 + 4*cx*cy))


FORMULAS = {"Gyroid": gyroid, "Schwarz P": schwarz_p, "Diamond": diamond, "Neovius": neovius}


def minimal_surface(surface, style, inside, size, periods, thickness, resolution):
    formula, shell, cube = FORMULAS[surface], style == "Shell", inside == "Cube"
    cell = size/resolution
    if shell and thickness < 1.5*cell:
        raise ValueError("The shell is too thin for this grid: use a thickness of at least %.3g, or a higher resolution" % (1.5*cell))

    # The sides of the cube are halfway between two grid points, with one layer
    # of points around it
    n = resolution + 2
    place = [(i - (n - 1)/2)*cell for i in range(n)]
    turn = 2*pi*periods/size
    sines, cosines = [sin(turn*p) for p in place], [cos(turn*p) for p in place]
    half = size/2

    def field(x, y, z, sx, cx, sy, cy, sz, cz):
        # The distance to the surface, near enough: the value of its formula
        # divided by how steep it is there
        value, gx, gy, gz = formula(sx, cx, sy, cy, sz, cz)
        distance = (abs(value) if shell else value)/(turn*sqrt(gx*gx + gy*gy + gz*gz + 0.05))
        if shell:
            distance -= thickness/2
        if cube:
            return max(distance, abs(x) - half, abs(y) - half, abs(z) - half)
        return max(distance, sqrt(x*x + y*y + z*z) - half)

    axis_values = list(zip(place, sines, cosines))
    values = [field(x, y, z, sx, cx, sy, cy, sz, cz)
              for z, sz, cz in axis_values for y, sy, cy in axis_values for x, sx, cx in axis_values]

    if min(values) >= 0:
        # Schwarz P and Neovius have no surface near the middle of a period
        raise ValueError("These values give no surface: the pattern is too large for the %s. Use more periods, at least 1" % inside.lower())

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

    return dlfl.surface(values, (n, n, n), cell, (place[0], place[0], place[0]), largest=True, crossing=crossing)


def make():
    # In a function: a variable called faces would take the place of the
    # command faces() in the script editor
    v = dlfl.values(GENERATOR)
    points, faces = minimal_surface(**v)
    open_edges = dlfl.createMesh(points, faces)
    print("%s: %d points, %d faces, %d open edges" % (v["surface"], len(points), len(faces), open_edges))


make()
