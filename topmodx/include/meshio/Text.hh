/*
 * Reading words and numbers from a text, whatever the language of the system:
 * the decimal point is always a point.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file Text.hh
 */

#ifndef _MESH_FILE_TEXT_HH_
#define _MESH_FILE_TEXT_HH_

#include <string>
#include <string_view>

namespace MeshFile {

  // What the readers throw, and read() returns as text
  struct Error {
    std::string text;
  };

  // A decimal number such as -1.5e-3. False for anything else, also for
  // "nan", "inf" and numbers that are too large.
  bool toNumber( std::string_view word, double& number );
  bool toInteger( std::string_view word, long long& number );

  std::string lowerCase( std::string_view word );

  // Walks through a text. Lines end with \n, \r\n or \r.
  class Text {
  public :
    explicit Text( std::string_view text ) : at(text.data()), end(text.data() + text.size()) {}

    // The next word, also from a later line; empty at the end
    std::string_view word( );
    // The next word of this line; empty at its end
    std::string_view wordInLine( );
    // The rest of this line. The next word is then from the next one.
    std::string_view restOfLine( );
    // Goes to the next line with a word before any '#'. False at the end.
    bool nextLine( );

    size_t left( ) const { return size_t(end - at); }
    size_t line( ) const { return number; }

    // Errors with the number of the line
    [[noreturn]] void fail( const std::string& what ) const;
    // Of a word that isn't the number it should be
    [[noreturn]] void failNumber( std::string_view word ) const;
    // Of another word than there should be, or only the start of it
    [[noreturn]] void failWord( const char *expected ) const;
    // Of a word that isn't there
    [[noreturn]] void failEnd( ) const;

    double toNumberOrFail( std::string_view word ) const;
    long long toIntegerOrFail( std::string_view word ) const;

  private :
    void newLine( );

    const char *at, *end;
    size_t number = 1;
  };

} // namespace MeshFile

#endif /* _MESH_FILE_TEXT_HH_ */
