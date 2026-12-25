# Two examples of modeling with the dlfl module. Run it in TopMod27's script
# editor with Script > Execute File; it loads the cube from topmodx/objs and
# saves the first model as cuberandom.obj in the current folder.

from dlfl import *
from random import *
from math import *
import os

cube = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "objs", "cube.obj")

# Load in an object
load(cube)

face = faces(False)[0]

# 360 degree Loop to use sine for distance/scaling with random twisting
for i in range(0,370,10):
    face = extrude( "cubical", face, abs(sin(radians(i)))+0.1,1, random()*20-10, abs(sin(radians(i)))+0.5 )

# Take the dual twice
dual()
dual()

# Subdivide the mesh
subdivide("doo-sabin")

# Save out as a new file
save("cuberandom.obj")

#####

load(cube)
face = faces(False)[0]

# Extrude with random lengths and scales
for i in range(14):
    t = random()
    s = random()
    face = extrude("cubical", face, t, 1, 0, s)

dual()
subdivide("checker",0.33)
dual()

# Punch the four-sided faces that touch a vertex with three edges
oldfaces = faces(False)
punchfaces = []
for face in oldfaces:
	if( faceInfo(face)['size'] == 4 ):
		vv,ee = walk(face)
		punch = False
		for v in vv:
			if( vertexInfo(v)['valence'] == 3 ):
				punch = True
		if( punch ):
			punchfaces += [face]

rind(punchfaces,True,0.8)
