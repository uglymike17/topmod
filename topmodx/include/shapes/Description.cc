/*
 * What a generator says about itself: see Description.hh.
 *
 * This file is part of TopMod27, free software under the GNU General Public
 * License, version 2: see COPYING.
 */

/**
 * \file Description.cc
 */

#include "Description.hh"

#include <algorithm>
#include <cmath>
#include <locale>
#include <set>
#include <sstream>

namespace Shapes {

  namespace {

    // As short as it can be, in every language
    std::string number( double x ) {
      for ( int digits = 6; ; digits += 3 ) {
	std::ostringstream out;
	out.imbue(std::locale::classic());
	out.precision(std::min(digits, 17));
	out << x;
	std::istringstream in(out.str());
	in.imbue(std::locale::classic());
	double back = 0;
	in >> back;
	if ( back == x || digits >= 17 ) return out.str();
      }
    }

    bool isLetter( char c ) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
    bool isDigit( char c ) { return c >= '0' && c <= '9'; }

    // Reads the small part of Python that a description needs. What goes wrong
    // is thrown as an Error, and doesn't leave this file.
    struct Error { std::string text; };

    class Reader {
      const std::string& s;
      size_t at;

    public:
      explicit Reader( const std::string& script ) : s(script), at(0) {
	if ( s.compare(0, 3, "\xef\xbb\xbf") == 0 ) at = 3;
      }

      // Goes to what is after GENERATOR =, a line of its own that is not in a
      // text, in brackets or in a comment
      bool find() {
	int depth = 0;
	bool lineStart = true;
	while ( at < s.size() ) {
	  const char c = s[at];
	  if ( lineStart && depth <= 0 && isLetter(c) ) {
	    const std::string name = word();
	    spaces();
	    if ( name == "GENERATOR" && is('=') && !(at + 1 < s.size() && s[at + 1] == '=') ) { ++at; return true; }
	    lineStart = false;
	    continue;
	  }
	  lineStart = c == '\n' || c == '\r';
	  if ( c == '#' ) comment();
	  else if ( c == '"' || c == '\'' ) { if ( !skipText() ) return false; }
	  else if ( c == '\\' ) { at += 2; if ( at <= s.size() && s[at - 1] == '\r' && is('\n') ) ++at; }
	  else {
	    if ( c == '(' || c == '[' || c == '{' ) ++depth;
	    if ( c == ')' || c == ']' || c == '}' ) --depth;
	    ++at;
	  }
	}
	return false;
      }

      // The value, and nothing after it on the line
      Literal whole() {
	spaces();
	const Literal value = literal(0);
	spaces();
	if ( at < s.size() && !is('\n') && !is('\r') && !is('#') && !is(';') ) wrong("there is more after the end of GENERATOR");
	return value;
      }

    private:
      [[noreturn]] void wrong( const std::string& what ) const {
	size_t line = 1;
	for ( size_t i = 0; i < std::min(at, s.size()); ++i )
	  if ( s[i] == '\n' || (s[i] == '\r' && !(i + 1 < s.size() && s[i + 1] == '\n')) ) ++line;
	throw Error{ "Line " + std::to_string(line) + ": " + what };
      }

      bool is( char c ) const { return at < s.size() && s[at] == c; }
      std::string word() {
	const size_t from = at;
	while ( at < s.size() && (isLetter(s[at]) || isDigit(s[at])) ) ++at;
	return s.substr(from, at - from);
      }
      void spaces() { while ( is(' ') || is('\t') || is('\f') ) ++at; }
      void comment() { while ( at < s.size() && !is('\n') && !is('\r') ) ++at; }
      // In brackets, a value goes on over more lines
      void blanks() {
	while ( at < s.size() ) {
	  if ( is('#') ) comment();
	  else if ( is(' ') || is('\t') || is('\f') || is('\n') || is('\r') ) ++at;
	  else return;
	}
      }

      size_t quotes() const { return s.compare(at, 3, std::string(3, s[at])) == 0 ? 3 : 1; }

      bool skipText() {
	const char quote = s[at];
	const size_t n = quotes();
	at += n;
	while ( at < s.size() ) {
	  if ( is('\\') ) { at += 2; continue; }
	  if ( is(quote) && (n == 1 || quotes() == 3) ) { at += n; return true; }
	  if ( n == 1 && is('\n') ) return false;
	  ++at;
	}
	return false;
      }

      std::string text() {
	const char quote = s[at];
	const size_t n = quotes();
	at += n;
	std::string out;
	while ( true ) {
	  if ( at >= s.size() || (n == 1 && (is('\n') || is('\r'))) ) wrong("a text without an end");
	  if ( is(quote) && (n == 1 || quotes() == 3) ) { at += n; return out; }
	  if ( !is('\\') ) { out += s[at++]; continue; }
	  ++at;
	  const char c = at < s.size() ? s[at] : ' ';
	  if ( c == 'n' ) out += '\n';
	  else if ( c == 't' ) out += '\t';
	  else if ( c == '\\' || c == '"' || c == '\'' ) out += c;
	  else if ( c == '\r' && at + 1 < s.size() && s[at + 1] == '\n' ) ++at;
	  else if ( c != '\n' ) wrong("a text with a \\ that can't be read here: use \\\\, \\n, \\t, \\\" or \\'");
	  ++at;
	}
      }

      Literal numeral() {
	const size_t from = at;
	std::string digits;
	if ( is('-') || is('+') ) { if ( is('-') ) digits = "-"; ++at; }
	Literal value;
	value.kind = Literal::Number;
	while ( at < s.size() && (isDigit(s[at]) || is('.') || is('_') || isLetter(s[at])
				  || ((is('-') || is('+')) && (s[at - 1] == 'e' || s[at - 1] == 'E'))) ) {
	  if ( !is('_') ) digits += s[at];
	  ++at;
	}
	std::istringstream in(digits);
	in.imbue(std::locale::classic());
	in >> value.number;
	if ( in.fail() || in.peek() != std::istringstream::traits_type::eof() || !std::isfinite(value.number) ) {
	  const std::string what = s.substr(from, at - from);
	  at = from;
	  wrong("\"" + what + "\" is not a number");
	}
	return value;
      }

      Literal literal( int depth ) {
	if ( depth > 20 ) wrong("too many brackets in each other");
	Literal value;
	if ( at >= s.size() ) wrong("the description has no end");
	const char c = s[at];
	if ( c == '"' || c == '\'' ) {
	  value.kind = Literal::Text;
	  while ( is('"') || is('\'') ) { // texts next to each other are one
	    value.text += text();
	    if ( depth > 0 ) blanks(); else spaces();
	  }
	}
	else if ( isDigit(c) || c == '.' || c == '-' || c == '+' ) value = numeral();
	else if ( isLetter(c) ) {
	  const size_t from = at;
	  const std::string name = word();
	  if ( name == "True" || name == "False" ) { value.kind = Literal::Truth; value.number = name == "True"; }
	  else if ( name != "None" ) {
	    at = from;
	    wrong("\"" + name + "\" can't be read without running the script: write the value itself");
	  }
	}
	else if ( c == '[' || c == '(' || c == '{' ) {
	  const char end = c == '[' ? ']' : c == '(' ? ')' : '}';
	  value.kind = c == '{' ? Literal::Dictionary : Literal::List;
	  ++at;
	  bool comma = false;
	  for ( blanks(); !is(end); blanks() ) {
	    if ( c == '{' ) {
	      if ( !is('"') && !is('\'') ) wrong(at >= s.size() ? "a { without its }" : "a name in quotes is missing");
	      const std::string name = literal(depth + 1).text;
	      blanks();
	      if ( !is(':') ) wrong("a : is missing after \"" + name + "\"");
	      ++at;
	      blanks();
	      for ( const auto& entry : value.entries ) if ( entry.first == name ) wrong("\"" + name + "\" is there twice");
	      value.entries.push_back({ name, literal(depth + 1) });
	    }
	    else {
	      if ( at >= s.size() ) wrong(std::string("a ") + c + " without its " + end);
	      value.items.push_back(literal(depth + 1));
	    }
	    blanks();
	    comma = is(',');
	    if ( comma ) ++at;
	    else if ( !is(end) ) wrong(at >= s.size() ? std::string("a ") + c + " without its " + end : std::string("a , or a ") + end + " is missing");
	  }
	  ++at;
	  // (5) is only a 5
	  if ( c == '(' && value.items.size() == 1 && !comma ) { const Literal one = value.items[0]; return one; }
	}
	else wrong("a value can't be read");
	return value;
      }
    };

    const char* const typeNames[] = { "number", "whole number", "choice", "yes/no" };

    std::string joinedNames( const std::vector<std::string>& names ) {
      std::string text;
      for ( size_t i = 0; i < names.size(); ++i ) text += (i == 0 ? "\"" : i + 1 == names.size() ? " or \"" : ", \"") + names[i] + "\"";
      return text;
    }

    const std::string& textOf( const Literal& literal, const std::string& what ) {
      if ( literal.kind != Literal::Text ) throw Error{ what + " must be a text in quotes" };
      return literal.text;
    }

    Value valueOf( const Literal& literal, size_t place ) {
      std::string who = "Value " + std::to_string(place + 1);
      if ( literal.kind != Literal::Dictionary ) throw Error{ who + " is not a { } with its name, label, type, default and help" };
      std::map<std::string, const Literal*> entries;
      static const std::vector<std::string> known = { "name", "label", "type", "default", "min", "max", "choices", "help" };
      for ( const auto& entry : literal.entries ) entries[entry.first] = &entry.second;
      const auto get = [&]( const char* name ) -> const Literal& {
	const auto found = entries.find(name);
	if ( found == entries.end() ) throw Error{ who + " has no \"" + name + "\"" };
	return *found->second;
      };
      Value value;
      value.name = textOf(get("name"), "The name of " + who);
      who += " (\"" + value.name + "\")";
      for ( const auto& entry : literal.entries )
	if ( std::find(known.begin(), known.end(), entry.first) == known.end() )
	  throw Error{ who + " has \"" + entry.first + "\", which isn't known. It can have " + joinedNames(known) };
      const auto text = [&]( const char* name ) { return textOf(get(name), "The " + std::string(name) + " of " + who); };
      value.label = text("label");
      value.help = text("help");
      const std::string type = text("type");
      const auto kind = std::find(typeNames, typeNames + 4, type);
      if ( kind == typeNames + 4 )
	throw Error{ who + " has the type \"" + type + "\". It must be " + joinedNames(std::vector<std::string>(typeNames, typeNames + 4)) };
      value.type = Value::Type(kind - typeNames);
      const bool numeric = value.type == Value::Number || value.type == Value::WholeNumber;
      for ( const char* name : { "min", "max" } )
	if ( !numeric && entries.count(name) ) throw Error{ who + " has \"" + name + "\", which only numbers have" };
      if ( value.type != Value::Choice && entries.count("choices") ) throw Error{ who + " has \"choices\", which only a choice has" };
      const auto numeral = [&]( const char* name ) {
	const Literal& l = get(name);
	if ( l.kind != Literal::Number ) throw Error{ "The " + std::string(name) + " of " + who + " must be a number" };
	return l.number;
      };
      if ( numeric ) {
	value.standard = numeral("default");
	value.least = numeral("min");
	value.most = numeral("max");
      }
      else if ( value.type == Value::YesNo ) {
	if ( get("default").kind != Literal::Truth ) throw Error{ "The default of " + who + " must be True or False" };
	value.standard = get("default").number;
      }
      else {
	const Literal& choices = get("choices");
	if ( choices.kind != Literal::List ) throw Error{ "The choices of " + who + " must be a list" };
	for ( const Literal& choice : choices.items ) value.choices.push_back(textOf(choice, "Each choice of " + who));
	value.standard = text("default");
      }
      return value;
    }

  } // namespace

  std::string Value::check( const Setting& setting ) const {
    const std::string who = label.empty() ? name : label;
    if ( type == Choice )
      return std::find(choices.begin(), choices.end(), setting.text) != choices.end() ? std::string()
	: who + " must be " + joinedNames(choices) + ", not \"" + setting.text + "\"";
    const double x = setting.number;
    if ( type == YesNo ) return x == 0 || x == 1 ? std::string() : who + " must be True or False";
    if ( !std::isfinite(x) || (type == WholeNumber && x != std::floor(x)) )
      return who + " must be a " + typeNames[type] + (std::isfinite(x) ? ", not " + number(x) : "");
    if ( x < least || x > most ) return who + " must be from " + number(least) + " to " + number(most) + ", not " + number(x);
    return std::string();
  }

  Settings Description::standard() const {
    Settings settings;
    for ( const Value& value : values ) settings[value.name] = value.standard;
    return settings;
  }

  std::string Description::check() const {
    std::set<std::string> names;
    for ( size_t i = 0; i < values.size(); ++i ) {
      const Value& v = values[i];
      const std::string who = "Value " + std::to_string(i + 1) + " (\"" + v.name + "\")";
      bool plain = !v.name.empty() && isLetter(v.name[0]);
      for ( char c : v.name ) plain = plain && (isLetter(c) || isDigit(c));
      if ( !plain ) return "The name of " + who + " must be of the letters a to z, digits and _";
      if ( !names.insert(v.name).second ) return who + " has the name of an earlier one";
      if ( v.label.empty() ) return who + " has an empty label";
      if ( v.type == Value::Choice ) {
	if ( v.choices.empty() ) return who + " has no choices";
	if ( std::set<std::string>(v.choices.begin(), v.choices.end()).size() != v.choices.size() ) return who + " has a choice twice";
      }
      if ( v.type == Value::Number || v.type == Value::WholeNumber ) {
	if ( !std::isfinite(v.least) || !std::isfinite(v.most) || v.least > v.most ) return "The min of " + who + " is more than its max";
	if ( v.type == Value::WholeNumber && (v.least != std::floor(v.least) || v.most != std::floor(v.most)
					      || std::fabs(v.least) > 1e9 || std::fabs(v.most) > 1e9) )
	  return "The min and max of " + who + " must be whole numbers of at most 1000000000";
      }
      const std::string wrong = v.check(v.standard);
      if ( !wrong.empty() ) return "The default of " + who + " is wrong: " + wrong;
    }
    return std::string();
  }

  std::string describe( const Literal& dictionary, Description& description ) {
    description = Description();
    try {
      if ( dictionary.kind != Literal::Dictionary ) return "GENERATOR is not a { } with \"values\"";
      Description d;
      bool values = false;
      for ( const auto& entry : dictionary.entries ) {
	if ( entry.first == "title" ) d.title = textOf(entry.second, "The title");
	else if ( entry.first == "group" ) d.group = textOf(entry.second, "The group");
	else if ( entry.first == "help" ) d.help = textOf(entry.second, "The help");
	else if ( entry.first == "values" ) {
	  if ( entry.second.kind != Literal::List ) return "\"values\" is not a list";
	  for ( size_t i = 0; i < entry.second.items.size(); ++i ) d.values.push_back(valueOf(entry.second.items[i], i));
	  values = true;
	}
	else return "GENERATOR has \"" + entry.first + "\", which isn't known. It can have \"title\", \"group\", \"help\" and \"values\"";
      }
      if ( !values ) return "GENERATOR has no \"values\"";
      const std::string wrong = d.check();
      if ( wrong.empty() ) description = d;
      return wrong;
    }
    catch ( const Error& error ) { return error.text; }
  }

  std::string readDescription( const std::string& script, Description& description, bool& found ) {
    description = Description();
    found = false;
    try {
      Reader reader(script);
      found = reader.find();
      return found ? describe(reader.whole(), description) : std::string();
    }
    catch ( const Error& error ) { return error.text; }
  }

} // end namespace
