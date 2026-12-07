#include "versions.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "text.h"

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
  s = toLower(s);
  if (!s.empty() && s[0] == 'v') s.erase(0, 1);  // tags such as v1.4.15
  Key k = { numbers(s.c_str()), {}, 4, false, {}, 0 };
  // the stage is the first tag of the text; a "pr" after it makes a prerelease of that stage
  static const char * const TAGS[] = { "alpha", "beta", "pr", "rc" };
  size_t at = std::string::npos;
  for (int i = 0; i < 4; ++i) {
    size_t p = s.find(TAGS[i]);
    if (p != std::string::npos && p < at) {
      at = p;
      k.stage = i;
    }
  }
  if (at != std::string::npos) {
    size_t after = at + strlen(TAGS[k.stage]);
    k.pre = numbers(s.c_str() + after);
    size_t pr = k.stage == 2 ? std::string::npos : s.find("pr", after);
    if (pr != std::string::npos) {
      k.prereleaseOf = true;
      k.sub = numbers(s.c_str() + pr + 2);
    }
  }
  size_t h = s.find("hotfix");
  if (h != std::string::npos) k.hotfix = strtoul(s.c_str() + h + 6, nullptr, 10);
  return k;
}

int versionKind(std::string const & version) {
  Key k = parseVersion(version);
  return k.prereleaseOf ? 2 : k.stage;
}

// -1, 0 or 1
static int compareKeys(Key const & x, Key const & y) {
  if (x.release != y.release) return x.release < y.release ? -1 : 1;
  if (x.stage != y.stage) return x.stage < y.stage ? -1 : 1;
  if (x.pre != y.pre) return x.pre < y.pre ? -1 : 1;
  if (x.prereleaseOf != y.prereleaseOf) return x.prereleaseOf ? -1 : 1;
  if (x.sub != y.sub) return x.sub < y.sub ? -1 : 1;
  if (x.hotfix != y.hotfix) return x.hotfix < y.hotfix ? -1 : 1;
  return 0;
}

bool releaseBefore(std::string const & version, const char * ref) {
  Key v = parseVersion(version);
  return !v.release.empty() && v.release < parseVersion(ref).release;
}

bool versionBefore(std::string const & version, const char * ref) {
  Key v = parseVersion(version);
  return !v.release.empty() && compareKeys(v, parseVersion(ref)) < 0;
}

bool sameReleaseLine(std::string const & a, std::string const & b) {
  std::vector<unsigned long> x = parseVersion(a).release, y = parseVersion(b).release;
  if (x.size() < 2 || y.size() < 2) return false;
  return x[0] == y[0] && x[1] == y[1];
}

int compareVersions(std::string const & a, std::string const & b) {
  return compareKeys(parseVersion(a), parseVersion(b));
}
