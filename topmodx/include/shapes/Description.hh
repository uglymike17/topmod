/*
 * What a generator says about itself: its place in the menu, an explanation,
 * and the values that can be set. A window can show them, and check what is
 * typed, without running the generator. It doesn't matter where a description
 * comes from: a script has it as a list at its top, which readDescription()
 * finds, and C++ code can fill one in.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file Description.hh
 */

#ifndef _DESCRIPTION_HH_
#define _DESCRIPTION_HH_

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Shapes {

  // What a value is set to: a choice has a text; a number, a whole number and
  // yes or no (1 or 0) have a number
  struct Setting {
    double number;
    std::string text;

    Setting( double n = 0 ) : number(n) {}
    Setting( const std::string& t ) : number(0), text(t) {}
    bool operator==( const Setting& other ) const { return number == other.number && text == other.text; }
    bool operator!=( const Setting& other ) const { return !(*this == other); }
  };
  typedef std::map<std::string, Setting> Settings;

  struct Value {
    enum Type { Number, WholeNumber, Choice, YesNo };

    std::string name;  // for the script
    std::string label; // for people
    Type type = Number;
    Setting standard;  // the default
    double least = 0, most = 0;       // of a number and a whole number
    std::vector<std::string> choices; // of a choice
    std::string help;  // a short explanation

    bool operator==( const Value& other ) const {
      return name == other.name && label == other.label && type == other.type && standard == other.standard && least == other.least
	&& most == other.most && choices == other.choices && help == other.help;
    }

    // What is wrong with this setting, or nothing
    std::string check( const Setting& setting ) const;
  };

  struct Description {
    std::string title; // in the menu and the window; empty for the file name
    std::string group; // in the menu; empty for none
    std::string help;  // about the generator
    std::vector<Value> values;

    bool operator==( const Description& other ) const {
      return title == other.title && group == other.group && help == other.help && values == other.values;
    }
    bool operator!=( const Description& other ) const { return !(*this == other); }

    Settings standard() const;
    // What is wrong with the description itself, or nothing
    std::string check() const;
  };

  // A plain value as Python writes it: None, True or False, a number, a text, a
  // list (or a tuple), or a dictionary
  struct Literal {
    enum Kind { Nothing, Truth, Number, Text, List, Dictionary };

    Kind kind = Nothing;
    double number = 0; // also 1 or 0 for a truth
    std::string text;
    std::vector<Literal> items;                            // of a list
    std::vector<std::pair<std::string, Literal> > entries; // of a dictionary
  };

  // The description out of the dictionary that a script has: gives what is
  // wrong, or nothing
  std::string describe( const Literal& dictionary, Description& description );

  // Finds the line GENERATOR = {...} in a script and reads it, without running
  // anything. found tells whether there is one. Gives what is wrong with it, or
  // nothing.
  std::string readDescription( const std::string& script, Description& description, bool& found );

} // end namespace

#endif /* _DESCRIPTION_HH_ */
