#include "offers.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "emulators.h"
#include "manifest.h"
#include "text.h"
#include "versions.h"

std::string versionOfAsset(std::string const & name, const char * emulator) {
  std::string stem = name.substr(0, name.rfind('.'));
  size_t n = strlen(emulator);
  if (stem.size() > n && strncasecmp(stem.c_str(), emulator, n) == 0) {
    if (strchr("-_. ", stem[n])) return stem.substr(n + 1);
    if (isdigit((unsigned char)stem[n])) return stem.substr(n);  // "ESPectrum1.0rc1"
  }
  return stem;
}

// A name for the card: without the characters FAT does not take
static std::string fileName(std::string s) {
  for (auto & c : s)
    if (strchr("\\/:*?\"<>|", c) || (unsigned char)c < 32) c = '_';
  return s;
}

std::string targetKey(Target t) {
  return t >= 1 && t <= (int)emulators().size() ? emulators()[t - 1].key : t == TARGET_LOADER ? "loader" : "";
}

std::string targetTitle(Target t) {
  return t >= 1 && t <= (int)emulators().size() ? emulators()[t - 1].title : t == TARGET_LOADER ? "Loader" : "";
}

static OfferState againstRunning(std::string const & version, std::string const & running) {
  if (running.empty()) return OFFER_NEW;
  int c = compareVersions(version, running);
  return c > 0 ? OFFER_NEW : c == 0 ? OFFER_INSTALLED : OFFER_OLDER;
}

std::vector<Offer> offersOf(std::string const & repo, Target emulator, std::vector<Release> const & releases,
                            bool prereleases, Installed const & have) {
  std::vector<Offer> out;
  for (auto const & r : releases) {
    if (r.draft || (r.prerelease && !prereleases)) continue;
    for (auto const & a : r.assets) {
      Offer o;
      o.repo = repo;
      o.tag = r.tag;
      o.asset = a.name;
      o.sha256 = a.sha256;
      o.published = r.published;
      o.size = a.size;
      o.prerelease = r.prerelease;
      if (emulator == TARGET_LOADER) {
        // loader-<version>.bin: the version starts with a digit (not loader-full- or loader-update-)
        static const char PREFIX[] = "loader-";
        size_t n = sizeof(PREFIX) - 1;
        if (strncmp(a.name.c_str(), PREFIX, n) != 0 || !endsWithNoCase(a.name, ".bin") ||
            !isdigit((unsigned char)a.name[n]))
          continue;
        o.target = TARGET_LOADER;
        o.version = a.name.substr(n, a.name.size() - n - 4);
        o.state = againstRunning(o.version, have.loader);
      } else {
        if (emulator < 1 || emulator > (int)emulators().size()) continue;
        EmulatorInfo const & e = emulators()[emulator - 1];
        o.target = emulator;
        if (!e.files.empty()) {
          // the files of the list: the version is the tag; saved with it in the name
          const std::string * suffix = nullptr;
          for (auto const & f : e.files)
            if (strcasecmp(f.first.c_str(), a.name.c_str()) == 0) suffix = &f.second;
          if (!suffix) continue;
          std::string tag = r.tag.size() > 1 && (r.tag[0] == 'v' || r.tag[0] == 'V') && isdigit((unsigned char)r.tag[1])
                                ? r.tag.substr(1)
                                : r.tag;
          o.version = tag + (suffix->empty() ? "" : "." + *suffix);
          size_t dot = a.name.rfind('.');
          o.file = fileName(e.title) + "." + o.version + (dot == std::string::npos ? ".bin" : a.name.substr(dot));
        } else {
          // the images of the emulator: its name first (not firmware.upg or firmware.bin, its own update)
          if (!endsWithNoCase(a.name, ".bin") && !endsWithNoCase(a.name, ".zip")) continue;
          const std::string * name = nullptr;
          for (const std::string * n : { &e.key, &e.title })
            if (!name && strncasecmp(a.name.c_str(), n->c_str(), n->size()) == 0) name = n;
          if (!name) continue;
          o.version = versionOfAsset(a.name, name->c_str());
          o.file = a.name;
        }
        auto f = have.files.find(emulator);
        o.state = f != have.files.end() && f->second.count(toLower(o.file)) ? OFFER_ON_CARD : OFFER_NEW;
      }
      if (o.file.empty()) o.file = o.asset;
      out.push_back(o);
    }
  }
  return out;
}

std::vector<Offer> offersOfManifest(std::string const & manifestUrl, Target emulator, WebManifest const & m,
                                    Installed const & have) {
  std::vector<Offer> out;
  std::string url = manifestFileUrl(manifestUrl, m.path);
  if (emulator < 1 || emulator > (int)emulators().size() || url.empty() || m.version.empty()) return out;
  Offer o;
  o.target = emulator;
  o.repo = manifestUrl;
  o.url = url;
  o.version = m.version.size() > 1 && (m.version[0] == 'v' || m.version[0] == 'V') ? m.version.substr(1) : m.version;
  o.tag = o.version;
  o.asset = url.substr(url.rfind('/') + 1);
  o.file = fileName(emulators()[emulator - 1].title) + "." + o.version + ".bin";
  auto f = have.files.find(emulator);
  o.state = f != have.files.end() && f->second.count(toLower(o.file)) ? OFFER_ON_CARD : OFFER_NEW;
  out.push_back(o);
  return out;
}

static std::string escaped(std::string const & s) {
  // tags and file names are simple, but a space or '+' must not break the address
  std::string out;
  for (unsigned char c : s) {
    if (isalnum(c) || strchr("-._~", c))
      out += (char)c;
    else {
      char t[4];
      snprintf(t, sizeof(t), "%%%02X", c);
      out += t;
    }
  }
  return out;
}

std::string offerUrl(Offer const & o) {
  if (!o.url.empty()) return o.url;
  return "https://github.com/" + o.repo + "/releases/download/" + escaped(o.tag) + "/" + escaped(o.asset);
}
