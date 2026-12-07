#include "text.h"

#include <ctype.h>
#include <string.h>
#include <strings.h>

std::string toLower(std::string s) {
  for (auto & c : s) c = (char)tolower((unsigned char)c);
  return s;
}

std::string trim(std::string const & s) {
  size_t first = 0, last = s.size();
  while (first < last && isspace((unsigned char)s[first])) ++first;
  while (last > first && isspace((unsigned char)s[last - 1])) --last;
  return s.substr(first, last - first);
}

bool endsWithNoCase(std::string const & s, const char * end) {
  size_t n = strlen(end);
  return s.size() >= n && strcasecmp(s.c_str() + s.size() - n, end) == 0;
}

std::vector<std::string> split(std::string const & s, char separator, bool trimParts) {
  std::vector<std::string> parts;
  size_t from = 0;
  for (;;) {
    size_t at = s.find(separator, from);
    std::string part = s.substr(from, at == std::string::npos ? std::string::npos : at - from);
    parts.push_back(trimParts ? trim(part) : part);
    if (at == std::string::npos) return parts;
    from = at + 1;
  }
}
