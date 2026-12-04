// Updates of the loader and of this app, received over WiFi (web.cpp).
// The loader is written into its partition from LOADER_BIN; this app cannot overwrite itself, so a
// new one is left in NETWORK_BIN for the loader, which installs it (NETWORK_START).
#pragma once
#include <string>
#include "store.h"

#include "files.h"

std::string loaderVersion();  // version of the app in the loader partition, empty if it is not valid
// Writes LOADER_BIN (checked already) into the loader partition and verifies it.
bool installLoader(uint32_t length, Progress const & progress);
// The loader partition does not hold a valid app (an update was cut short) and LOADER_BIN does:
// writes it again. False if there was nothing to repair or it could not be done.
bool repairLoader(Progress const & progress);

enum SystemResult {
  SYSTEM_LOADER_INSTALLED,  // written into the loader partition and verified
  SYSTEM_NETWORK_SAVED,     // saved as NETWORK_BIN with NETWORK_START: restart to install it
  SYSTEM_REJECTED,          // not a whole image of the loader or of this app (app.project says which)
  SYSTEM_FAILED,            // card or flash error
};
// A loader or network app image received into 'part' (on the card): checked whole, then installed
// as above. app: what the image is, filled in.
SystemResult installSystem(std::string const & part, AppInfo & app, Progress const & progress);
