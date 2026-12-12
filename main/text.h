// Small text helpers shared by the modules. Plain C++, tested on the PC (tests/).
#pragma once
#include <string>
#include <vector>

// The text in lower case (ASCII letters only).
std::string toLower(std::string s);

// The text without the spaces, tabs and line ends at both ends.
std::string trim(std::string const & s);

// True if the text ends with `end`, comparing without case (ASCII letters only).
bool endsWithNoCase(std::string const & s, const char * end);

// The parts of the text between the separators; an empty text gives one empty part.
// trimParts: each part without the spaces at both ends.
std::vector<std::string> split(std::string const & s, char separator, bool trimParts = false);
