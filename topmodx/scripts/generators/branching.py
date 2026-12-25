# A branching structure, such as a tree or a coral: it starts at the bottom and
# grows, a step at a time, towards points at random that attract the branches
# near them ("space colonization"). A point that a branch has reached is gone.
#
# Run it from the Generators menu, which shows its values, or with Script >
# Execute File. It replaces the model; Edit > Undo brings the old one back.
#
# This file is part of TopMod27, free software under the GNU General Public
# License, version 2: see COPYING.

GENERATOR = {
    "title": "Branching",
    "group": "Growth",
    "help": "Branches that grow from the bottom towards random points, thicker near their start.",
    "values": [
        {"name": "seed", "label": "Seed", "type": "whole number", "default": 1, "min": 0, "max": 9999,
         "help": "Another number gives other points"},
        {"name": "points", "label": "Points", "type": "whole number", "default": 120, "min": 1, "max": 1000,
         "help": "How many points it grows towards: more give more branches"},
        {"name": "step", "label": "Branch length", "type": "number", "default": 0.08, "min": 0.03, "max": 0.4,
         "help": "Of the straight pieces that it grows by: shorter ones bend more smoothly"},
        {"name": "start", "label": "Thickness at the start", "type": "number", "default": 0.2, "min": 0.04, "max": 0.6,
         "help": "Of the stem at the bottom; the whole is about 2 high"},
        {"name": "tips", "label": "Thickness at the tips", "type": "number", "default": 0.05, "min": 0.03, "max": 0.3,
         "help": "Of the last branches: thinner ones need a finer grid, and more time"},
    ],
}

from math import sqrt
from random import Random

import dlfl

ROOT = (0.0, -1.0, 0.0)
MIDDLE, RADIUS = (0.0, 0.2, 0.0), 0.8  # of the ball with the points


def toward(a, b):
    """The direction from a to b, and how far it is."""
    d = [q - p for p, q in zip(a, b)]
    length = sqrt(d[0]*d[0] + d[1]*d[1] + d[2]*d[2])
    return [p/length for p in d] if length > 0 else [0.0, 1.0, 0.0], length


def grow(seed, count, step):
    """The nodes, and for each the one that it grew from."""
    random = Random(seed)
    targets = []
    while len(targets) < count:
        p = [2*random.random() - 1 for _ in range(3)]
        if p[0]*p[0] + p[1]*p[1] + p[2]*p[2] <= 1:
            targets.append(tuple(m + RADIUS*c for m, c in zip(MIDDLE, p)))
    nodes, parents = [ROOT], [None]
    # The nearest node of each target, and how far it is
    nearest = [(toward(ROOT, t)[1], 0) for t in targets]
    alive = [i for i in range(count) if nearest[i][0] > step]
    while alive:
        pulled = {}
        for i in alive:
            pulled.setdefault(nearest[i][1], []).append(i)
        first = len(nodes)
        reached = set()
        for node, pulling in pulled.items():
            at = nodes[node]
            pull = [0.0, 0.0, 0.0]
            for i in pulling:
                pull = [a + b for a, b in zip(pull, toward(at, targets[i])[0])]
            if sum(p*p for p in pull) < 1e-6:  # from opposite sides
                pull = toward(at, targets[pulling[0]])[0]
            direction = toward((0, 0, 0), pull)[0]
            new = tuple(p + step*d for p, d in zip(at, direction))
            # Targets on both sides can hold a branch in the same place. Then
            # it grows straight to the nearest one, and that one is done.
            if any(parents[k] == node and toward(nodes[k], new)[1] < step/4 for k in range(node + 1, first)):
                i = min(pulling, key=lambda i: nearest[i][0])
                reached.add(i)
                direction, length = toward(at, targets[i])
                new = tuple(p + min(step, length)*d for p, d in zip(at, direction))
            nodes.append(new)
            parents.append(node)
        for i in alive:
            t = targets[i]
            for k in range(first, len(nodes)):
                p = nodes[k]
                x, y, z = p[0] - t[0], p[1] - t[1], p[2] - t[2]
                square = x*x + y*y + z*z
                if square < nearest[i][0]*nearest[i][0]:
                    nearest[i] = (sqrt(square), k)
        alive = [i for i in alive if i not in reached and nearest[i][0] > step]
    return nodes, parents


def branching(seed, points, step, start, tips):
    if start < tips:
        raise ValueError("The branches must be thicker at the start than at the tips: %.3g is less than %.3g" % (start, tips))
    nodes, parents = grow(seed, points, step)
    # How many tips each node carries. A branch is as thick as all that it
    # carries together: its cross-section is the sum of theirs.
    carries = [0]*len(nodes)
    for k in range(len(nodes) - 1, -1, -1):
        carries[k] = carries[k] or 1
        if k:
            carries[parents[k]] += carries[k]
    most = sqrt(carries[0]) - 1
    share = [(sqrt(c) - 1)/most if most > 0 else 1 - k/max(1, len(nodes) - 1) for k, c in enumerate(carries)]
    radius = [(tips + (start - tips)*s)/2 for s in share]
    lines = [(nodes[parents[k]], nodes[k], radius[parents[k]], radius[k]) for k in range(1, len(nodes))]
    return dlfl.tubes(lines or [(ROOT, ROOT, start/2)], tips/2/1.1)


def make():
    # In a function: a variable called faces would take the place of the
    # command faces() in the script editor
    points, faces = branching(**dlfl.values(GENERATOR))
    open_edges = dlfl.createMesh(points, faces)
    print("Branching: %d points, %d faces, %d open edges" % (len(points), len(faces), open_edges))


make()
