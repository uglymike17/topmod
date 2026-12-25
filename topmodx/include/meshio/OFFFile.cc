/*
 * OFF files: a line with "OFF", a line with the numbers of points, faces and
 * edges, then a line for each point and for each face. Colours and other
 * values at the end of a line are skipped, and so are comments.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file OFFFile.cc
 */

#include "Readers.hh"

namespace MeshFile {

  void readOFF( std::string_view contents, Mesh& mesh ) {
    Text text(contents);
    if ( !text.nextLine() ) throw Error{ "This is not an OFF file" };
    std::string_view word = text.wordInLine();
    long long points = 0, faces = 0;

    // The word may have letters before it, for more values at each point: ST,
    // C and N. With 4 or n the points aren't in 3D. It may also be left out.
    if ( !toInteger(word, points) ) {
      const size_t size = word.size();
      if ( size < 3 || word.substr(size-3) != "OFF" ) throw Error{ "This is not an OFF file" };
      std::string_view kind = word.substr(0, size-3);
      if ( kind.substr(0, 2) == "ST" ) kind.remove_prefix(2);
      if ( kind.substr(0, 1) == "C" ) kind.remove_prefix(1);
      if ( kind.substr(0, 1) == "N" ) kind.remove_prefix(1);
      if ( kind == "4" || kind == "n" || kind == "4n" ) throw Error{ "This OFF file is not in 3D" };
      if ( !kind.empty() ) throw Error{ "This is not an OFF file" };
      word = text.wordInLine();
      if ( lowerCase(word) == "binary" ) throw Error{ "Binary OFF files can't be read, only text ones" };
      if ( word.empty() || word[0] == '#' ) {
	text.restOfLine();
	if ( !text.nextLine() ) text.failEnd();
	word = text.wordInLine();
      }
      points = text.toIntegerOrFail(word);
    }
    faces = text.toIntegerOrFail(text.wordInLine());
    text.restOfLine(); // the number of edges, which nobody needs
    // Each has at least a line, so that a wrong number can't ask for more
    // memory than the file is large
    if ( points < 0 || faces < 0 || (unsigned long long)points > text.left() || (unsigned long long)faces > text.left() )
      throw Error{ "The file is damaged or cut off: it can't hold " + std::to_string(points) + " points and "
	+ std::to_string(faces) + " faces" };

    mesh.points.reserve(size_t(points));
    for ( long long i = 0; i < points; ++i ) {
      if ( !text.nextLine() ) text.failEnd();
      Vector3d p;
      for ( int k = 0; k < 3; ++k ) p[k] = text.toNumberOrFail(text.wordInLine());
      mesh.points.push_back(p);
      text.restOfLine();
    }
    mesh.faces.reserve(size_t(faces));
    for ( long long i = 0; i < faces; ++i ) {
      if ( !text.nextLine() ) text.failEnd();
      const long long size = text.toIntegerOrFail(text.wordInLine());
      if ( size < 0 || (unsigned long long)size > text.left() ) text.fail("a face can't have " + std::to_string(size) + " corners");
      DLFL::MeshFace face;
      for ( long long k = 0; k < size; ++k ) face.push_back(text.toIntegerOrFail(text.wordInLine()));
      mesh.faces.push_back(face);
      text.restOfLine();
    }
    if ( text.nextLine() ) text.fail("the file goes on after its last face");
  }

} // namespace MeshFile
