// Version texts of the emulators and of the loader, in the order of the menu: by their numbers,
// then release, release candidate (rc), prerelease (pr), beta, alpha ("hotfixN", in some old names,
// counts as one more number). A leading 'v'
// (release tags) is ignored. Plain C++, tested on the PC (tests/).
#pragma once
#include <string>
#include <vector>

// Sortable form of a version such as "1.0rc1.1.villena" or "0.84.1 alpha". A prerelease of a
// release candidate ("1.0rc2.pr3") goes before that release candidate.
struct Key {
  std::vector<unsigned long> release, pre;
  int stage;                       // alpha 0, beta 1, pr 2, rc 3, final 4 (the first of them in the text)
  bool prereleaseOf;               // a "pr" after the stage: a prerelease of it
  std::vector<unsigned long> sub;  // its numbers
  unsigned long hotfix;
};
Key parseVersion(std::string s);
// The kind of a version for the menu and its filter, as Key::stage, but a prerelease of a release
// candidate ("1.0rc2.pr3") is a prerelease (2), not a release candidate
int versionKind(std::string const & version);

// -1, 0 or 1 (the variant text after the numbers, such as ".villena", is not compared)
int compareVersions(std::string const & a, std::string const & b);
// True if the release numbers of version are lower than those of ref ("0.84" < "0.84.1");
// false if version has no numbers
bool releaseBefore(std::string const & version, const char * ref);
// True if version goes before ref in the order of the menu ("0.90.pr4" < "0.90.pr5" < "0.90");
// false if version has no numbers
bool versionBefore(std::string const & version, const char * ref);
// True if both versions have the same first two release numbers ("1.5.rc5" and "1.5.rc6"):
// settings are only offered between those, as a new line may need clean ones (ESPectrum 1.5)
bool sameReleaseLine(std::string const & a, std::string const & b);
