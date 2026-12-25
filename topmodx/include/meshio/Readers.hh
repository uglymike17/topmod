/*
 * The reader of each file type. They throw an Error (see Text.hh) for a file
 * that they can't read; MeshFile::parse() checks the points and faces.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file Readers.hh
 */

#ifndef _MESH_FILE_READERS_HH_
#define _MESH_FILE_READERS_HH_

#include "MeshFile.hh"
#include "Text.hh"

#include <cstdint>
#include <cstring>

namespace MeshFile {

  void readSTL( std::string_view contents, Mesh& mesh );
  void readPLY( std::string_view contents, Mesh& mesh );
  void readOFF( std::string_view contents, Mesh& mesh );

  // A whole number of the given size, out of a binary file
  inline uint64_t bytesAt( const char *at, size_t size, bool bigEndian = false ) {
    uint64_t n = 0;
    for ( size_t i = 0; i < size; ++i )
      n = n << 8 | (unsigned char)at[bigEndian ? i : size-1-i];
    return n;
  }

  inline float floatAt( const char *at, bool bigEndian = false ) {
    const uint32_t bits = uint32_t(bytesAt(at, 4, bigEndian));
    float number;
    static_assert(sizeof number == sizeof bits, "a float has 4 bytes");
    std::memcpy(&number, &bits, sizeof number);
    return number;
  }

  inline double doubleAt( const char *at, bool bigEndian = false ) {
    const uint64_t bits = bytesAt(at, 8, bigEndian);
    double number;
    static_assert(sizeof number == sizeof bits, "a double has 8 bytes");
    std::memcpy(&number, &bits, sizeof number);
    return number;
  }

} // namespace MeshFile

#endif /* _MESH_FILE_READERS_HH_ */
