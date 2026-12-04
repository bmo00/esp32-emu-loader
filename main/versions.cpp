#include "versions.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static std::vector<unsigned long> numbers(const char * p) {
  std::vector<unsigned long> v;
  while (isdigit((unsigned char)*p)) {
    char * end;
    v.push_back(strtoul(p, &end, 10));
    p = end;
    if (*p == '.' && isdigit((unsigned char)p[1])) ++p;
  }
  return v;
}

Key parseVersion(std::string s) {
  for (auto & c : s) c = tolower((unsigned char)c);
  if (!s.empty() && s[0] == 'v') s.erase(0, 1);  // tags such as v1.4.15
  Key k = { numbers(s.c_str()), {}, 4, 0 };
  static const char * const TAGS[] = { "alpha", "beta", "pr", "rc" };
  for (int i = 0; i < 4; ++i) {
    size_t p = s.find(TAGS[i]);
    if (p != std::string::npos) { k.stage = i; k.pre = numbers(s.c_str() + p + strlen(TAGS[i])); break; }
  }
  size_t h = s.find("hotfix");
  if (h != std::string::npos) k.hotfix = strtoul(s.c_str() + h + 6, nullptr, 10);
  return k;
}

bool releaseBefore(std::string const & version, const char * ref) {
  Key v = parseVersion(version);
  return !v.release.empty() && v.release < parseVersion(ref).release;
}

bool versionBefore(std::string const & version, const char * ref) {
  Key v = parseVersion(version), r = parseVersion(ref);
  if (v.release.empty()) return false;
  if (v.release != r.release) return v.release < r.release;
  if (v.stage != r.stage) return v.stage < r.stage;
  if (v.pre != r.pre) return v.pre < r.pre;
  return v.hotfix < r.hotfix;
}

bool sameReleaseLine(std::string const & a, std::string const & b) {
  std::vector<unsigned long> x = parseVersion(a).release, y = parseVersion(b).release;
  if (x.size() < 2 || y.size() < 2) return false;
  return x[0] == y[0] && x[1] == y[1];
}


int compareVersions(std::string const & a, std::string const & b) {
  Key x = parseVersion(a), y = parseVersion(b);
  if (x.release != y.release) return x.release < y.release ? -1 : 1;
  if (x.stage != y.stage) return x.stage < y.stage ? -1 : 1;
  if (x.pre != y.pre) return x.pre < y.pre ? -1 : 1;
  if (x.hotfix != y.hotfix) return x.hotfix < y.hotfix ? -1 : 1;
  return 0;
}
