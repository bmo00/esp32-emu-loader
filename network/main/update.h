// Updates of the loader and of this app, received over WiFi (web.cpp).
// The loader is written into its partition from LOADER_BIN; this app cannot overwrite itself, so a
// new one is left in NETWORK_BIN for the loader, which installs it (NETWORK_START).
#pragma once
#include <string>
#include "store.h"

std::string loaderVersion();  // version of the app in the loader partition, empty if it is not valid
// Writes LOADER_BIN (checked already) into the loader partition and verifies it.
bool installLoader(uint32_t length, Progress const & progress);
// The loader partition does not hold a valid app (an update was cut short) and LOADER_BIN does:
// writes it again. False if there was nothing to repair or it could not be done.
bool repairLoader(Progress const & progress);
