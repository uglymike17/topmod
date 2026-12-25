/*
 * Files of other programs: see MeshFile.hh.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file MeshFile.cc
 */

#include "MeshFile.hh"
#include "Readers.hh"

#include <filesystem>
#include <fstream>
#include <new>
#include <stdexcept>

namespace MeshFile {

  Type typeOf( const std::string& fileName ) {
    const size_t dot = fileName.find_last_of("./\\");
    const std::string ext = dot == std::string::npos ? "" : lowerCase(std::string_view(fileName).substr(dot));
    return ext == ".stl" ? STL : ext == ".ply" ? PLY : ext == ".off" ? OFF : None;
  }

  std::string parse( Type type, const std::string& contents, Mesh& mesh ) {
    mesh = Mesh();
    try {
      if ( contents.empty() ) return "The file is empty";
      switch ( type ) {
      case STL: readSTL(contents, mesh); break;
      case PLY: readPLY(contents, mesh); break;
      case OFF: readOFF(contents, mesh); break;
      default: return "This type of file is not known";
      }
      mesh.report = DLFL::checkMesh(mesh.points, mesh.faces);
      return mesh.report.error;
    } catch ( const Error& error ) {
      return error.text;
    } catch ( const std::bad_alloc& ) {
      return "There is not enough memory for this file";
    } catch ( const std::length_error& ) {
      return "There is not enough memory for this file";
    }
  }

  std::string read( const std::string& fileName, Mesh& mesh ) {
    std::string contents;
    try {
      std::ifstream file( std::filesystem::u8path(fileName), std::ios::binary );
      if ( !file.seekg(0, std::ios::end) ) return "The file can't be read";
      const std::streamoff size = file.tellg();
      if ( size < 0 || !file.seekg(0) ) return "The file can't be read";
      if ( (unsigned long long)size > contents.max_size() ) return "The file is too large";
      contents.resize(size_t(size));
      if ( size > 0 && !file.read(&contents[0], size) ) return "The file can't be read";
    } catch ( const std::bad_alloc& ) {
      return "There is not enough memory for this file";
    } catch ( const std::exception& ) {
      return "The file can't be read";
    }
    return parse(typeOf(fileName), contents, mesh);
  }

} // namespace MeshFile
