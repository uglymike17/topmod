/*
 * Files of other programs: STL, PLY and OFF. They are read into points and
 * faces, and DLFL::buildMesh() makes the model. OBJ and DLFL files, which
 * TopMod27 also saves, are read by DLFLObject itself.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file MeshFile.hh
 */

#ifndef _MESH_FILE_HH_
#define _MESH_FILE_HH_

#include <DLFLBuild.hh>

#include <string>

namespace MeshFile {

  enum Type { None, STL, PLY, OFF };

  // The type of a file by its extension, or None
  Type typeOf( const std::string& fileName );

  struct Mesh {
    DLFL::Vector3dArray points;
    DLFL::MeshFaceArray faces;
    DLFL::MeshReport report; // of DLFL::checkMesh()
  };

  // Reads what is in a file and checks it. Returns what is wrong, or an empty
  // text. The mesh is then one that DLFL::buildMesh() takes.
  std::string parse( Type type, const std::string& contents, Mesh& mesh );

  // The same with a file. Its name is in UTF-8.
  std::string read( const std::string& fileName, Mesh& mesh );

} // namespace MeshFile

#endif /* _MESH_FILE_HH_ */
