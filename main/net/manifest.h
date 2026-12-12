// The manifest of a web installer (ESP Web Tools: the "Install" button of a web page that flashes the
// board from the browser), read to offer the image it flashes in the WiFi mode:
//   { "name": "ESPectrum", "version": "1.5",
//     "builds": [ { "chipFamily": "ESP32", "parts": [ { "path": "ESPectrum-1.5.bin", "offset": 0 } ] } ] }
// Plain C++, tested on the PC (tests/).
#pragma once
#include <stdint.h>
#include <string>

struct WebManifest {
  std::string name, version;
  std::string path;     // of the image to flash, as the manifest gives it (relative or absolute)
  uint32_t offset = 0;  // where it is flashed: 0 for a whole flash image, 0x10000 for an app alone
};

// Reads the build for the ESP32: its only part, or its app (offset 0x10000) when it has several.
// False if the text is not a manifest or has nothing the loader can use.
bool parseManifest(std::string const & json, WebManifest & out);

// The address of `path` from the manifest at `manifestUrl`, as a browser resolves it, without the
// query (?via=... counts the installs of the page)
std::string manifestFileUrl(std::string const & manifestUrl, std::string const & path);
