/*
 * Numbers as text, for files.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file NumberText.hh
 */

#ifndef _NUMBER_TEXT_HH_
#define _NUMBER_TEXT_HH_

#include <charconv>
#include <cmath>
#include <ostream>
#include <string_view>
#include <type_traits>

// A number with as few digits as give back exactly the same number, and with a
// decimal point and no separators in every language of the system:
//   o << NumberText(0.5) << ' ' << NumberText(1/3.0);
// writes 0.5 0.3333333333333333. The precision and the other settings of the
// stream don't change it. Much faster than trying with how many digits a stream
// gives back the number.
class NumberText {
public :
  explicit NumberText( double number ) {
    // As people write it, where that isn't long: 100000 instead of 1e+05
    const double size = std::fabs(number);
    const bool plain = number == 0 || (size >= 1e-4 && size < 1e15);
    end = ( plain ? std::to_chars(text, text + sizeof text, number, std::chars_format::fixed)
      : std::to_chars(text, text + sizeof text, number) ).ptr;
  }

  template <class Integer, class = std::enable_if_t<std::is_integral<Integer>::value> >
  explicit NumberText( Integer number ) : end(std::to_chars(text, text + sizeof text, number).ptr) { }

  // Points into this object
  std::string_view view( ) const { return std::string_view(text, size_t(end - text)); }

  friend std::ostream& operator << ( std::ostream& o, const NumberText& number ) {
    return o.write(number.text, number.end - number.text);
  }

private :
  // The longest is 24 characters, as -2.2250738585072014e-308
  char text[40];
  char *end;
};

#endif /* _NUMBER_TEXT_HH_ */
