# Extrusions written with the commands of the dlfl module. Run it in
# TopMod27's script editor, then call the functions, for example:
#   myextrude(faces(False)[0], 0.5, 3)
#   mywaveextrude(faces(False)[0], 0.2, 8)

from dlfl import *
from math import *

def scalarAdd(a,t):
    return (t[0]+a,t[1]+a,t[2]+a)

def scalarMult(s,t):
    return (s*t[0],s*t[1],s*t[2])

def vectorAdd(x,y):
    return (x[0]+y[0], x[1]+y[1], x[2]+y[2])

def vectorMinus(x,y):
    return (x[0]-y[0], x[1]-y[1], x[2]-y[2])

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

def facesOf(edge):
    """The two faces on an edge"""
    info = edgeInfo(edge)
    return {info['cornerA'][0], info['cornerB'][0]}

def connectFaces(oldface, newface):
    """Connects the edges of a face with those of a copy of it. The first
    connection makes the two faces one, so the next ones are on that face."""
    vsoldface,esoldface = walk(oldface)
    vsnewface,esnewface = walk(newface)
    first = True
    while len(esnewface) > 0 and len(esoldface) > 0:
        enew = esnewface.pop(0)
        eold = esoldface.pop()
        if first:
            fnew, fold = newface, oldface
            first = False
        else:
            fnew = fold = (facesOf(enew) & facesOf(eold)).pop()
        connEdges(enew,fnew,eold,fold)

def myextrude( faceid, dist, segs ):
    """Extrudes a face along its normal segs times, dist each time"""
    for i in range(segs):
        # Grab face normal
        norm = scalarMult(dist, faceInfo(faceid)['normal'])
        # Grab the vertices of the face
        vv,ee = walk(faceid)
        newvertexcoords = []
        for v in vv:
            newvertexcoords.append(vectorAdd(vertexInfo(v)['coords'], norm))
        f1,f2 = createFace(newvertexcoords)
        connectFaces(faceid, f2)
        faceid = f1
    return faceid

def mywaveextrude( faceid, dist, segs ):
    """Extrudes a face like myextrude, but scales each copy by a wave"""
    faceinfo = faceInfo(faceid)
    normal = faceinfo['normal']
    centroid = faceinfo['centroid']
    vv,ee = walk(faceid)
    coords = [vertexInfo(v)['coords'] for v in vv]
    for i in range(segs):
        cdist = dist*(i+1)
        norm = scalarMult(cdist,normal)
        newvertexcoords = []
        for vcoord in coords:
            vcoord = vectorMinus(vcoord,centroid)
            vcoord = scalarMult(0.5*sin(2.1*cdist)+1.1*cos(0.6*cdist),vcoord)
            vcoord = vectorAdd(vcoord,centroid)
            vcoord = vectorAdd(vcoord,norm)
            newvertexcoords.append(vcoord)
        f1,f2 = createFace(newvertexcoords)
        connectFaces(faceid, f2)
        faceid = f1
    return faceid
