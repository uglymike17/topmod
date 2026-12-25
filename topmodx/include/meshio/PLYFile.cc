/*
 * PLY files, text and binary in both byte orders. The header says what each
 * element of the file is made of. Only the coordinates of the "vertex"
 * elements and the point numbers of the "face" elements are used.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file PLYFile.cc
 */

#include "Readers.hh"

namespace MeshFile {

  namespace {

    enum Number { NoNumber, Int8, UInt8, Int16, UInt16, Int32, UInt32, Float, Double };

    Number numberNamed( std::string_view name ) {
      static const struct { const char *name; Number number; } names[] = {
	{ "char", Int8 }, { "uchar", UInt8 }, { "short", Int16 }, { "ushort", UInt16 },
	{ "int", Int32 }, { "uint", UInt32 }, { "float", Float }, { "double", Double },
	{ "int8", Int8 }, { "uint8", UInt8 }, { "int16", Int16 }, { "uint16", UInt16 },
	{ "int32", Int32 }, { "uint32", UInt32 }, { "float32", Float }, { "float64", Double } };
      for ( const auto& n : names ) if ( name == n.name ) return n.number;
      return NoNumber;
    }

    size_t sizeOf( Number number ) {
      switch ( number ) {
      case Int8: case UInt8: return 1;
      case Int16: case UInt16: return 2;
      case Double: return 8;
      default: return 4;
      }
    }

    bool isInteger( Number number ) { return number != Float && number != Double; }

    struct Property {
      std::string name;
      Number number = NoNumber;
      Number count = NoNumber; // of a list: the number before it
    };

    struct Element {
      std::string name;
      long long count = 0;
      std::vector<Property> properties;

      int indexOf( const char *property ) const {
	for ( size_t i = 0; i < properties.size(); ++i ) if ( properties[i].name == property ) return int(i);
	return -1;
      }
    };

    // The numbers after the header, one by one
    class Numbers {
    public :
      Numbers( std::string_view all, bool text, bool bigEndian )
	: text(all), at(all.data()), end(all.data() + all.size()), isText(text), bigEndian(bigEndian) {}

      double number( Number type ) {
	if ( isText ) return text.toNumberOrFail(text.word());
	if ( isInteger(type) ) return double(integer(type));
	const char *n = take(sizeOf(type));
	return type == Float ? double(floatAt(n, bigEndian)) : doubleAt(n, bigEndian);
      }

      long long integer( Number type ) {
	if ( isText ) return text.toIntegerOrFail(text.word());
	const uint64_t n = bytesAt(take(sizeOf(type)), sizeOf(type), bigEndian);
	switch ( type ) {
	case Int8: return int8_t(n);
	case Int16: return int16_t(n);
	case Int32: return int32_t(n);
	default: return (long long)n;
	}
      }

      void skip( Number type, long long count ) {
	if ( isText ) {
	  for ( long long i = 0; i < count; ++i ) if ( text.word().empty() ) text.failEnd();
	  return;
	}
	if ( (unsigned long long)count > left() ) cutOff();
	take(size_t(count) * sizeOf(type));
      }

      // At least this many bytes are still to come in a file with this many
      // numbers. In a text each takes one, and so does the space between them.
      size_t left( ) const { return isText ? text.left() : size_t(end - at); }

      // Only spaces may follow the last number
      void atTheEnd( ) {
	if ( !isText ) {
	  text = Text(std::string_view(at, size_t(end - at)));
	}
	if ( !text.word().empty() ) throw Error{ "The file is damaged: it goes on after its last element" };
      }

    private :
      const char *take( size_t size ) {
	if ( size > size_t(end - at) ) cutOff();
	const char *n = at;
	at += size;
	return n;
      }
      [[noreturn]] void cutOff( ) const { throw Error{ "The file is cut off: it ends too early" }; }

      Text text;
      const char *at, *end;
      bool isText, bigEndian;
    };

    // The lines of the header all end in the same way. In a binary file the
    // numbers follow at once, and the first one may look like a line end.
    class Header {
    public :
      explicit Header( std::string_view contents ) : contents(contents) {
	const size_t first = contents.find_first_of("\r\n");
	lineEnd = first == std::string_view::npos || contents[first] == '\n' ? "\n"
	  : contents.substr(first, 2) == "\r\n" ? "\r\n" : "\r";
      }

      std::string_view line( ) {
	const size_t to = contents.find(lineEnd, at);
	if ( to == std::string_view::npos ) throw Error{ "The file is cut off in its header" };
	const std::string_view found = contents.substr(at, to - at);
	at = to + lineEnd.size();
	return found;
      }
      std::string_view rest( ) const { return contents.substr(at); }

    private :
      std::string_view contents, lineEnd;
      size_t at = 0;
    };

  } // namespace

  void readPLY( std::string_view contents, Mesh& mesh ) {
    if ( contents.substr(0, 3) != "ply" || contents.find_first_of(" \t\r\n") != 3 ) throw Error{ "This is not a PLY file" };
    Header header(contents);
    header.line();
    std::string format;
    std::vector<Element> elements;
    for ( ;; ) {
      const std::string_view line = header.line();
      const auto wrong = [&line]( ) {
	std::string shown;
	for ( char c : line.substr(0, 60) ) shown += c >= 32 && c < 127 ? c : '?';
	return Error{ "The header has a line that can't be read: \"" + shown + "\"" };
      };
      Text words(line);
      const std::string_view word = words.word();
      if ( word.empty() || word == "comment" || word == "obj_info" ) continue;
      if ( word == "end_header" ) break;
      if ( word == "format" ) {
	format = std::string(words.word());
	if ( format != "ascii" && format != "binary_little_endian" && format != "binary_big_endian" ) throw wrong();
      }
      else if ( word == "element" ) {
	Element element;
	element.name = std::string(words.word());
	if ( !toInteger(words.word(), element.count) || element.count < 0 ) throw wrong();
	elements.push_back(element);
      }
      else if ( word == "property" && !elements.empty() ) {
	Property property;
	std::string_view type = words.word();
	if ( type == "list" ) {
	  property.count = numberNamed(words.word());
	  if ( property.count == NoNumber || !isInteger(property.count) ) throw wrong();
	  type = words.word();
	}
	property.number = numberNamed(type);
	property.name = std::string(words.word());
	if ( property.number == NoNumber || property.name.empty() ) throw wrong();
	elements.back().properties.push_back(property);
      }
      else throw wrong();
    }
    if ( format.empty() ) throw Error{ "The header doesn't say which format the file has" };

    Numbers numbers(header.rest(), format == "ascii", format == "binary_big_endian");
    bool hasPoints = false, hasFaces = false;
    for ( const Element& element : elements ) {
      if ( element.properties.empty() || element.count == 0 ) continue;
      // Each has at least a byte, so that a wrong number can't ask for more
      // memory than the file is large
      if ( (unsigned long long)element.count > numbers.left() )
	throw Error{ "The file is damaged or cut off: it can't hold " + std::to_string(element.count)
	  + " elements \"" + element.name.substr(0, 40) + "\"" };

      int xyz[3] = { -1, -1, -1 }, corners = -1;
      if ( element.name == "vertex" && !hasPoints ) {
	hasPoints = true;
	const char *names[3] = { "x", "y", "z" };
	for ( int k = 0; k < 3; ++k ) {
	  xyz[k] = element.indexOf(names[k]);
	  if ( xyz[k] < 0 || element.properties[size_t(xyz[k])].count != NoNumber )
	    throw Error{ std::string("The points have no ") + names[k] };
	}
	mesh.points.reserve(size_t(element.count));
      }
      else if ( element.name == "face" && !hasFaces ) {
	hasFaces = true;
	corners = element.indexOf("vertex_indices");
	if ( corners < 0 ) corners = element.indexOf("vertex_index");
	if ( corners < 0 || element.properties[size_t(corners)].count == NoNumber
	     || !isInteger(element.properties[size_t(corners)].number) )
	  throw Error{ "The faces have no list of points" };
	mesh.faces.reserve(size_t(element.count));
      }

      for ( long long i = 0; i < element.count; ++i ) {
	Vector3d point;
	for ( int p = 0; p < int(element.properties.size()); ++p ) {
	  const Property& property = element.properties[size_t(p)];
	  if ( property.count == NoNumber ) {
	    if ( p == xyz[0] ) point[0] = numbers.number(property.number);
	    else if ( p == xyz[1] ) point[1] = numbers.number(property.number);
	    else if ( p == xyz[2] ) point[2] = numbers.number(property.number);
	    else numbers.skip(property.number, 1);
	    continue;
	  }
	  const long long size = numbers.integer(property.count);
	  if ( size < 0 || (unsigned long long)size > numbers.left() )
	    throw Error{ "The file is damaged or cut off: it can't hold a list of " + std::to_string(size) };
	  if ( p == corners ) {
	    DLFL::MeshFace face(static_cast<size_t>(size));
	    for ( long long& corner : face ) corner = numbers.integer(property.number);
	    mesh.faces.push_back(std::move(face));
	  }
	  else numbers.skip(property.number, size);
	}
	if ( xyz[0] >= 0 ) mesh.points.push_back(point);
      }
    }
    numbers.atTheEnd();
    if ( !hasPoints ) throw Error{ "The file holds no points" };
    if ( !hasFaces ) throw Error{ "The file holds no faces, only points" };
  }

} // namespace MeshFile
