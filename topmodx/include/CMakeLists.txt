# The geometry core: no Qt, no Python.
#   vecmat    vectors, matrices and quaternions
#   dlflcore  the doubly linked face list mesh structure, and file reading/writing
#   dlflaux   the modeling and remeshing operations
#   meshio    files of other programs: STL, PLY and OFF
#   shapes    points and faces for the generators

find_package(OpenGL REQUIRED)

add_library(vecmat STATIC
  vecmat/Matrix3x3.cc
  vecmat/Matrix4x4.cc
  vecmat/Vector.cc
  vecmat/Vector2d.cc
  vecmat/Vector3d.cc
  vecmat/Vector4d.cc)
target_include_directories(vecmat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} vecmat)

add_library(dlflcore STATIC
  dlflcore/DLFLBuild.cc
  dlflcore/DLFLCommon.cc
  dlflcore/DLFLCore.cc
  dlflcore/DLFLCoreExt.cc
  dlflcore/DLFLOpenEdges.cc
  dlflcore/DLFLEdge.cc
  dlflcore/DLFLFace.cc
  dlflcore/DLFLFaceVertex.cc
  dlflcore/DLFLFile.cc
  dlflcore/DLFLFileAlt.cc
  dlflcore/DLFLObject.cc
  dlflcore/DLFLPicture.cc
  dlflcore/DLFLStored.cc
  dlflcore/DLFLVertex.cc)
target_include_directories(dlflcore PUBLIC dlflcore)
# Vertices and edges can still draw themselves, hence OpenGL
target_link_libraries(dlflcore PUBLIC vecmat OpenGL::GL OpenGL::GLU)

add_library(dlflaux STATIC
  dlflaux/DLFLCast.cc
  dlflaux/DLFLConnect.cc
  dlflaux/DLFLConvexHull.cc
  dlflaux/DLFLCrust.cc
  dlflaux/DLFLDual.cc
  dlflaux/DLFLExtrude.cc
  dlflaux/DLFLMeshSmooth.cc
  dlflaux/DLFLMultiConnect.cc
  dlflaux/DLFLSculpting.cc
  dlflaux/DLFLSubdiv.cc)
target_include_directories(dlflaux PUBLIC dlflaux)
target_link_libraries(dlflaux PUBLIC dlflcore)

add_library(meshio STATIC
  meshio/MeshFile.cc
  meshio/OFFFile.cc
  meshio/PLYFile.cc
  meshio/STLFile.cc
  meshio/Text.cc
  meshio/Writers.cc)
target_include_directories(meshio PUBLIC meshio)
target_link_libraries(meshio PUBLIC dlflcore)

add_library(shapes STATIC
  shapes/Description.cc
  shapes/GridSurface.cc
  shapes/Tubes.cc)
target_include_directories(shapes PUBLIC shapes)
target_link_libraries(shapes PUBLIC dlflcore)
