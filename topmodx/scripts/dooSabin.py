# Doo-Sabin remeshing, written with the commands of the dlfl module.
# Run it in TopMod27's script editor: it remeshes the model in the window.

from dlfl import *
import math

def add2tuples(x,y):
	return (x[0]+y[0], x[1]+y[1], x[2]+y[2])

def scalarMult(s,t):
	return (s*t[0],s*t[1],s*t[2])

def deleteData(oldedges):
	# Deleting the edges of the old mesh takes its faces and vertices too
	for e in oldedges:
		deleteEdge(e)

def connEdges(e1,f1,e2,f2):
	c1 = getCorner(e1,f1)
	c2 = getCorner(e2,f2)
	c1p = saveCorner(c1)
	c2p = saveCorner(c2)
	c1n = next(c1)
	c2n = next(c2)
	c1np = saveCorner(c1n)
	c2np = saveCorner(c2n)
	if( next(c1) != c2n and prev(c1) != c2n ):
		e,c1,c2n,c3,c4 = insertEdge(c1,c2n,False)
	c1  = restoreCorner(c1p)
	c2  = restoreCorner(c2p)
	c1n = restoreCorner(c1np)
	c2n = restoreCorner(c2np)
	if( next(c1n) != c2 and prev(c1n) != c2 ):
		e,c1n,c2,c3,c4 = insertEdge(c1n,c2,False)

def newFaceOf(edge):
	"""The face on an edge that createFace() made"""
	info = edgeInfo(edge)
	for corner in (info['cornerA'], info['cornerB']):
		if faceInfo(corner[0])['type'] == "new":
			return corner[0]
	return None

def doosabin():
	"""Doo-Sabin Remeshing Algorithm"""
	# Store old info to delete later
	oldfaces = faces(False)
	oldedges = edges(False)
	# For each old edge, the edges of the new faces that take its place
	newedges = {e: [] for e in oldedges}
	# Compute the coordinates for each face
	for f in oldfaces:
		vv,ee = walk(f)
		numVerts = len(vv)
		newvertexcoords = []
		# compute the new coordinates
		for i, v1 in enumerate(vv):
			vcoordnew = (0,0,0)
			for j, v2 in enumerate(vv):
				vcoord = vertexInfo(v2)['coords']
				if i == j:
					coeff = 0.25 + 5.0/(4.0*numVerts)
				else:
					coeff = ( 3.0+2.0*math.cos(2.0*(i-j)*math.pi/numVerts) )/( 4.0*numVerts )
				vcoordnew = add2tuples( vcoordnew, scalarMult(coeff,vcoord))
			newvertexcoords.append(vcoordnew)
		# create a new face with the new coordinates
		nf1,nf2 = createFace(newvertexcoords) # will mark nf1,nf2 as "new"
		# pair the edges of the old face with those of the new one
		vw,ew = walk(f)
		vw2,ew2 = walk(nf2)
		while len(ew) > 0 and len(ew2) > 0:
			newedges[ew.pop(0)].append(ew2.pop())
	# Delete old stuff
	deleteData(oldedges)
	# Go through and connect half-edges
	for e in oldedges:
		if len(newedges[e]) != 2:
			raise error("Edge %d is not between two faces" % e)
		e1, e2 = newedges[e]
		connEdges(e1, newFaceOf(e1), e2, newFaceOf(e2))
	# Done with Doo-Sabin remeshing algorithm

doosabin()
