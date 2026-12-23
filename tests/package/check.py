# Run by the package test in TopMod's window, with cube.obj open:
#   TopMod.exe --script check.py objs\cube.obj
# Writes what it found to the JSON file that TOPMOD_CHECK_RESULT names.

import json
import math
import os
import sys

import dlfl

result = {
    "python": sys.version.split()[0],
    "prefix": sys.prefix,
    "path": sys.path,
    "flags_isolated": sys.flags.isolated,
    "faces": len(dlfl.faces(False)),
    "edges": len(dlfl.edges(False)),
    "verts": len(dlfl.verts(False)),
}

dlfl.subdivide("catmull-clark")
result["subdivided"] = [len(dlfl.faces(False)), len(dlfl.edges(False)), len(dlfl.verts(False))]

# The cube's corners are at distance sqrt(3) * half its side from the middle;
# after Catmull-Clark the farthest vertex is nearer, and math must work
farthest = max(math.sqrt(sum(c * c for c in dlfl.vertexInfo(v)["coords"])) for v in dlfl.verts(False))
result["farthest"] = farthest

out = os.environ["TOPMOD_CHECK_RESULT"]
with open(out + ".part", "w") as f:
    json.dump(result, f, indent=1)
os.replace(out + ".part", out)
