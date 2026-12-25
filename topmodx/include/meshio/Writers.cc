/*
 * Writes PLY and OFF files: see MeshFile.hh.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file Writers.cc
 */

#include "MeshFile.hh"
#include "Text.hh"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <locale>
#include <sstream>
#include <unordered_map>

namespace MeshFile {

  namespace {

    // The points and faces of a model, as they go into a file. Only points of
    // faces with at least 3 corners: a file can't hold other faces.
    struct Lists {
      std::vector<DLFL::DLFLVertexPtr> points;
      std::vector<std::vector<size_t>> faces;
      size_t mostCorners = 0;
    };

    Lists listsOf( const DLFL::DLFLObject& object ) {
      Lists lists;
      std::unordered_map<const DLFL::DLFLVertex*, size_t> numbers;
      std::vector<DLFL::DLFLVertexPtr> corners;
      for ( DLFL::DLFLFacePtr face : object.getFaceList() ) {
        corners.clear();
        if ( DLFL::DLFLFaceVertexPtr first = face->front() ) {
          DLFL::DLFLFaceVertexPtr corner = first;
          do {
            corners.push_back(corner->getVertexPtr());
            corner = corner->next();
          } while ( corner != first );
        }
        if ( corners.size() < 3 ) continue;
        lists.faces.emplace_back();
        for ( DLFL::DLFLVertexPtr point : corners ) {
          const auto added = numbers.emplace(point, lists.points.size());
          if ( added.second ) lists.points.push_back(point);
          lists.faces.back().push_back(added.first->second);
        }
        lists.mostCorners = std::max(lists.mostCorners, corners.size());
      }
      return lists;
    }

    // With as few digits as give back the same number, and a decimal point in
    // every language of the system
    class NumberText {
    public :
      NumberText( ) { text.imbue(std::locale::classic()); }

      std::string operator()( double number ) {
        std::string written;
        for ( int digits : { 6, 9, 15, 16, 17 } ) {
          text.str(std::string());
          text.precision(digits);
          text << number;
          written = text.str();
          double back;
          if ( toNumber(written, back) && back == number ) break;
        }
        return written;
      }

    private :
      std::ostringstream text;
    };

  }

  void write( Type type, std::ostream& o, const DLFL::DLFLObject& object ) {
    const Lists lists = listsOf(object);
    const std::string points = std::to_string(lists.points.size()), faces = std::to_string(lists.faces.size());
    if ( type == PLY )
      o << "ply\nformat ascii 1.0\ncomment made by TopMod27\nelement vertex " << points
        << "\nproperty double x\nproperty double y\nproperty double z\nelement face " << faces
        // Most programs expect uchar. It holds up to 255.
        << "\nproperty list " << (lists.mostCorners > 255 ? "int" : "uchar") << " int vertex_indices\nend_header\n";
    else if ( type == OFF )
      o << "OFF\n" << points << " " << faces << " 0\n";
    else {
      o.setstate(std::ios::failbit);
      return;
    }

    NumberText number;
    for ( DLFL::DLFLVertexPtr point : lists.points ) {
      const Vector3d p = point->getCoords();
      o << number(p[0]) << ' ' << number(p[1]) << ' ' << number(p[2]) << '\n';
    }
    // As text: a stream would put separators into the numbers in some languages
    for ( const std::vector<size_t>& face : lists.faces ) {
      o << std::to_string(face.size());
      for ( size_t point : face ) o << ' ' << std::to_string(point);
      o << '\n';
    }
  }

  bool write( const std::string& fileName, const DLFL::DLFLObject& object ) {
    // Before the file is opened, which empties it
    const Type type = typeOf(fileName);
    if ( type != PLY && type != OFF ) return false;
    std::ofstream file( std::filesystem::u8path(fileName), std::ios::binary );
    if ( file ) write(type, file, object);
    file.close();
    return !file.fail();
  }

} // namespace MeshFile
