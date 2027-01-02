/*
 * Words and numbers in a text: see Text.hh.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file Text.cc
 */

#include "Text.hh"

#include <algorithm>
#include <charconv>
#include <climits>
#include <cstdint>
#include <locale>
#include <sstream>

namespace MeshFile {

  static bool isDigit( char c ) { return c >= '0' && c <= '9'; }
  static bool isLineEnd( char c ) { return c == '\n' || c == '\r'; }
  static bool isSpace( char c ) { return c == ' ' || c == '\t' || c == '\v' || c == '\f' || isLineEnd(c); }

  bool toNumber( std::string_view word, double& number ) {
    size_t i = 0;
    bool negative = false;
    if ( i < word.size() && (word[i] == '-' || word[i] == '+') ) negative = word[i++] == '-';

    // The digits as a whole number, times ten to the power of exponent
    uint64_t digits = 0;
    int significant = 0;
    long exponent = 0;
    bool any = false, point = false;
    for ( ; i < word.size(); ++i ) {
      if ( word[i] == '.' && !point ) { point = true; continue; }
      if ( !isDigit(word[i]) ) break;
      any = true;
      if ( significant > 0 || word[i] != '0' ) {
	// 19 digits fit; the rest only counts for the size
	if ( significant < 19 ) digits = 10*digits + uint64_t(word[i] - '0');
	significant++;
	if ( point && significant <= 19 ) exponent--;
	if ( !point && significant > 19 ) exponent++;
      }
      else if ( point ) exponent--;
    }
    if ( !any ) return false;
    if ( i < word.size() ) {
      if ( word[i] != 'e' && word[i] != 'E' ) return false;
      ++i;
      bool down = false;
      if ( i < word.size() && (word[i] == '-' || word[i] == '+') ) down = word[i++] == '-';
      if ( i == word.size() ) return false;
      long power = 0;
      for ( ; i < word.size(); ++i ) {
	if ( !isDigit(word[i]) ) return false;
	power = std::min(10*power + (word[i] - '0'), 100000000L);
      }
      exponent += down ? -power : power;
    }

    // Where the first digit is: 1 for 1.5
    const long size = exponent + std::min(significant, 19);
    if ( digits == 0 || size < -300 ) { number = 0; return true; }
    if ( size > 300 ) return false;

    static const double powers[] = { 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11,
      1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };
    if ( significant <= 19 && digits <= (uint64_t(1) << 53) && exponent >= -22 && exponent <= 22 ) {
      // Both are exact, so that the result is rounded only once
      number = exponent < 0 ? double(digits) / powers[-exponent] : double(digits) * powers[exponent];
      if ( negative ) number = -number;
      return true;
    }
#ifdef __cpp_lib_to_chars // not yet for these numbers in the library of every Mac
    if ( word[0] == '+' ) word.remove_prefix(1);
    const auto read = std::from_chars(word.data(), word.data() + word.size(), number);
    return read.ec == std::errc() && read.ptr == word.data() + word.size();
#else
    // Not strtod(): that takes the decimal point of the system's language
    std::istringstream in{std::string(word)};
    in.imbue(std::locale::classic());
    return bool(in >> number);
#endif
  }

  bool toInteger( std::string_view word, long long& number ) {
    size_t i = 0;
    bool negative = false;
    if ( i < word.size() && (word[i] == '-' || word[i] == '+') ) negative = word[i++] == '-';
    if ( i == word.size() ) return false;
    long long n = 0;
    for ( ; i < word.size(); ++i ) {
      if ( !isDigit(word[i]) ) return false;
      if ( n > (LLONG_MAX - 9) / 10 ) return false;
      n = 10*n + (word[i] - '0');
    }
    number = negative ? -n : n;
    return true;
  }

  std::string lowerCase( std::string_view word ) {
    std::string lower(word);
    for ( char& c : lower ) if ( c >= 'A' && c <= 'Z' ) c = char(c - 'A' + 'a');
    return lower;
  }

  void Text::newLine( ) {
    if ( *at == '\r' && at+1 < end && at[1] == '\n' ) ++at;
    ++at;
    ++number;
  }

  std::string_view Text::word( ) {
    while ( at < end && isSpace(*at) ) {
      if ( isLineEnd(*at) ) newLine();
      else ++at;
    }
    return wordInLine();
  }

  std::string_view Text::wordInLine( ) {
    while ( at < end && isSpace(*at) && !isLineEnd(*at) ) ++at;
    const char *start = at;
    while ( at < end && !isSpace(*at) ) ++at;
    return std::string_view(start, size_t(at - start));
  }

  std::string_view Text::restOfLine( ) {
    const char *start = at;
    while ( at < end && !isLineEnd(*at) ) ++at;
    const std::string_view rest(start, size_t(at - start));
    if ( at < end ) newLine();
    return rest;
  }

  bool Text::nextLine( ) {
    while ( at < end ) {
      if ( *at == '#' ) restOfLine();
      else if ( isLineEnd(*at) ) newLine();
      else if ( isSpace(*at) ) ++at;
      else return true;
    }
    return false;
  }

  void Text::fail( const std::string& what ) const {
    throw Error{ "Line " + std::to_string(number) + ": " + what };
  }

  void Text::failWord( const char *expected ) const {
    if ( at == end ) failEnd();
    fail(std::string("\"") + expected + "\" is missing");
  }

  void Text::failNumber( std::string_view word ) const {
    if ( word.empty() ) failEnd();
    if ( word[0] == '#' ) fail("a number is missing");
    // Not all of it, and nothing that can't be shown
    std::string shown;
    for ( char c : word.substr(0, 40) ) shown += c >= 32 && c < 127 ? c : '?';
    fail("\"" + shown + ( word.size() > 40 ? "...\"" : "\"" ) + " is not a number that can be read here");
  }

  void Text::failEnd( ) const {
    if ( at == end ) throw Error{ "The file is cut off: it ends too early, in line " + std::to_string(number) };
    fail("a number is missing");
  }

  double Text::toNumberOrFail( std::string_view word ) const {
    double n = 0;
    if ( !toNumber(word, n) ) failNumber(word);
    return n;
  }

  long long Text::toIntegerOrFail( std::string_view word ) const {
    long long n = 0;
    if ( !toInteger(word, n) ) failNumber(word);
    return n;
  }

} // namespace MeshFile
