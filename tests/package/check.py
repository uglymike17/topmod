# Run by the package test in TopMod27's window, with cube.obj open:
#   topmod27.exe --script check.py objs\cube.obj
# Writes what it found to the JSON file that TOPMOD_CHECK_RESULT names.

import hashlib
import json
import math
import os
import random
import sys
import time

import dlfl

result = {
    "python": sys.version.split()[0],
    "prefix": sys.prefix,
    "path": sys.path,
    "flags_isolated": sys.flags.isolated,
    # Where the AppImage runs from
    "appdir": os.environ.get("APPDIR"),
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

# The bundled Python has no OpenSSL: hashlib takes Python's own SHA-256, and
# random's seed from a text goes through its SHA-512
result["sha256"] = hashlib.sha256(b"TopMod").hexdigest()
random.seed("TopMod")
result["random"] = random.random()
try:
    import ssl
    result["ssl"] = True
except ImportError:
    result["ssl"] = False

# From the folder of this script, which Python looks in while it runs
try:
    import checkhelper
    result["helper"] = checkhelper.WHICH
except ImportError as e:
    result["helper"] = str(e)
# The test runs TopMod27 in a folder that has cwdonly.py: Python must not
# look there
try:
    import cwdonly
    result["cwdonly"] = cwdonly.__file__
except ImportError:
    result["cwdonly"] = None

# The generators of the package, in the folder of the Generators menu, each
# with small values. Reading them from here leaves no __pycache__ in the
# package.
SMALL = {
    "branching.py": {"points": 20},
    "fractals.py": {"level": 1},
    "lattice.py": {"x": 1, "y": 1, "z": 1, "resolution": 12},
    "tpms.py": {"periods": 1, "resolution": 26},
    "voronoi.py": {"cells": 6, "resolution": 40},
}
folders = [os.path.join(sys.prefix, *path) for path in (
    ("scripts", "generators"), ("share", "topmod27", "scripts", "generators"), ("Resources", "scripts", "generators"))]
# Not next(): in the script editor that is a command of dlfl
folder = ([f for f in folders if os.path.isdir(f)] + [None])[0]
result["generators"] = sorted(os.listdir(folder)) if folder else []
result["made"] = {}
create_mesh, values = dlfl.createMesh, dlfl.values
for name in result["generators"]:
    made = []

    def counted(points, faces):
        made.append((len(faces), create_mesh(points, faces)))
        return made[-1][1]
    started = time.perf_counter()
    dlfl.createMesh = counted
    dlfl.values = lambda generator: dict(values(generator), **SMALL.get(name, {}))
    try:
        with open(os.path.join(folder, name), encoding="utf-8") as f:
            exec(compile(f.read(), name, "exec"), {"__name__": "__main__"})
        result["made"][name] = {
            "seconds": round(time.perf_counter() - started, 1),
            "open_edges": made[0][1],
            "faces": len(dlfl.faces(False)),
            "made": made[0][0],
        }
    except Exception as e:
        result["made"][name] = {"error": "%s: %s" % (type(e).__name__, e)}
    finally:
        dlfl.createMesh, dlfl.values = create_mesh, values

out = os.environ["TOPMOD_CHECK_RESULT"]
with open(out + ".part", "w") as f:
    json.dump(result, f, indent=1)
os.replace(out + ".part", out)
