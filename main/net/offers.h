// What the GitHub releases offer: for each release, the file the loader can use and its version,
// and how it compares with what the board has. Plain C++, tested on the PC (tests/).
//   loader repository (update_repo): loader-<version>.bin -> the loader (menu and WiFi mode in one
//                                    app); other files are not offered
//   emulator repositories:           the .bin and .zip files named after the emulator (not
//                                    firmware.upg or firmware.bin, the emulator's own update), version
//                                    from the name: "ESPectrum.1.4.15.bin" -> 1.4.15. An extra emulator
//                                    with a list of files: those files, version from the tag, saved as
//                                    <name>.<tag>[.<suffix>].bin (emulators.h)
#pragma once
#include <map>
#include <set>
#include <stdint.h>
#include <string>
#include <vector>

#include "releases.h"

// What an offer is for: the loader, or 1 + the position of an emulator in emulators() (emulators.h)
typedef int Target;
static const Target TARGET_LOADER = 0, TARGET_ESPECTRUM = 1, TARGET_CPCESP = 2, TARGET_MSPX = 3;
static const Target TARGET_CLOCK = -1;  // not an offer: the clock step of a search (updates.h)
static const Target TARGET_LIST = -2;   // nor this: the step of the list of known images
std::string targetKey(Target t);        // "loader" or the folder of the emulator
std::string targetTitle(Target t);      // "Loader" or the name of the emulator

enum OfferState {
  OFFER_NEW,        // newer than the loader running / not on the card
  OFFER_ON_CARD,    // an emulator file with that name is on the card already
  OFFER_INSTALLED,  // the same version as the loader running
  OFFER_OLDER,      // older than the loader running
};
static const char * const OFFER_STATE_KEY[] = { "new", "on_card", "installed", "older" };

struct Offer {
  Target target;
  std::string repo, tag, version, asset, sha256, published;  // the address: offerUrl()
  std::string file;  // name on the card: the asset, or one with the version when the asset has none
  std::string url;   // where it is downloaded from: a web installer; empty: the GitHub release asset
  uint32_t size = 0;
  bool prerelease = false;
  OfferState state = OFFER_NEW;
  int fit = 0;  // Fit (fingerprint.h): whether it suits this board, as far as the database knows
};

// What the board has, to give each offer its state
struct Installed {
  std::string loader;                             // version running
  std::map<Target, std::set<std::string>> files;  // emulator file names on the card, lower case
};

// The offers of one repository, newest first. emulator: TARGET_ESPECTRUM... or TARGET_LOADER for
// the loader repository. Drafts are skipped, and
// prereleases unless 'prereleases'.
std::vector<Offer> offersOf(std::string const & repo, Target emulator, std::vector<Release> const & releases,
                            bool prereleases, Installed const & have);

// The offer of the manifest of a web installer (manifest.h) at `manifestUrl`: its version, saved as
// <name>.<version>.bin; none if the manifest gives no image
struct WebManifest;
std::vector<Offer> offersOfManifest(std::string const & manifestUrl, Target emulator, WebManifest const & m,
                                    Installed const & have);

// Version of an emulator file: its name without the emulator name and the extension
std::string versionOfAsset(std::string const & name, const char * emulator);

// Download address of an offer: its url, or https://github.com/<repo>/releases/download/<tag>/<file>
std::string offerUrl(Offer const & o);
