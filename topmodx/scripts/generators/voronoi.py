# A Voronoi frame inside a cube, closed all around: random points share the
# cube among them, each one the part that is nearest to it, and round bars run
# along the edges of these parts.
#
# Run it from the Generators menu, which shows its values, or with Script >
# Execute File. It replaces the model; Edit > Undo brings the old one back.
#
# This file is part of TopMod27, free software under the GNU General Public
# License, version 2: see COPYING.

GENERATOR = {
    "title": "Voronoi Frame",
    "group": "Structural",
    "help": "Round bars along the edges of the parts into which random points divide a cube.",
    "values": [
        {"name": "size", "label": "Size", "type": "number", "default": 2, "min": 0.5, "max": 10,
         "help": "The width of the cube"},
        {"name": "cells", "label": "Cells", "type": "whole number", "default": 16, "min": 1, "max": 60,
         "help": "How many points share the cube"},
        {"name": "radius", "label": "Bar radius", "type": "number", "default": 0.055, "min": 0.02, "max": 0.5,
         "help": "Of the bars, in the units of the size"},
        {"name": "seed", "label": "Seed", "type": "whole number", "default": 1, "min": 0, "max": 9999,
         "help": "Another number gives another frame"},
        {"name": "resolution", "label": "Resolution", "type": "whole number", "default": 56, "min": 10, "max": 120,
         "help": "Grid cells across the width: more is finer, and slower"},
    ],
}

from math import atan2, sqrt
from random import Random

import dlfl


def clipped(faces, normal, distance, size):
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
            if not cap or max(abs(a - b) for a, b in zip(p, cap[-1])) > 1e-9*size:
                cap.append(p)
        if len(cap) >= 3:
            kept.append(cap)
    return kept


def cross(a, b):
    return [a[1]*b[2] - a[2]*b[1], a[2]*b[0] - a[0]*b[2], a[0]*b[1] - a[1]*b[0]]


def length(a):
    return sqrt(sum(x*x for x in a))


def frame_edges(half, size, cells, seed):
    """The edges of the Voronoi cells in a cube from -half to half."""
    random = Random(seed)
    seeds = [tuple((2*random.random() - 1)*half for _ in range(3)) for _ in range(cells)]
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
                body = clipped(body, [q - p for p, q in zip(a, b)], sum(q*q - p*p for p, q in zip(a, b))/2, size)
        for face in body:
            for i, q in enumerate(face):
                # The same edge comes from each cell around it
                name = tuple(sorted(tuple(round(c/size*1e6) for c in p) for p in (face[i - 1], q)))
                if name[0] != name[1]:
                    edges.setdefault(name, (face[i - 1], q))
    return list(edges.values())


def voronoi(size, cells, radius, seed, resolution):
    cell = size/resolution
    if radius < cell:
        raise ValueError("The bars are too thin for this grid: use a radius of at least %.3g, or a higher resolution" % cell)
    if radius > size/4:
        raise ValueError("The bars are too thick for the cube: use a radius of at most %.3g" % (size/4))
    # The bars just touch the sides of the cube
    return dlfl.tubes([(a, b, radius) for a, b in frame_edges(size/2 - radius, size, cells, seed)], cell, blend=0)


def make():
    # In a function: a variable called faces would take the place of the
    # command faces() in the script editor
    points, faces = voronoi(**dlfl.values(GENERATOR))
    open_edges = dlfl.createMesh(points, faces)
    print("Voronoi frame: %d points, %d faces, %d open edges" % (len(points), len(faces), open_edges))


make()
