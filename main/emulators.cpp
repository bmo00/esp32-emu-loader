#include "emulators.h"

#include <ctype.h>
#include <strings.h>

#include "text.h"

static const int BUILT_IN = 3;

static EmulatorInfo builtIn(const char * key, const char * title, const char * system, const char * models) {
  EmulatorInfo e;
  e.key = key;
  e.title = title;
  e.system = system;
  e.models = models;
  return e;
}

static std::vector<EmulatorInfo> & all() {
  static std::vector<EmulatorInfo> list = {
    builtIn("espectrum", "ESPectrum", "ZX Spectrum",
            "48K · 128K · +2 · +2A · +3 · Pentagon · TK90X · TK95 · ZX81 (ROM)"),
    builtIn("cpcesp", "CPCESP", "Amstrad CPC", "CPC 464 · 664 · 6128"),
    builtIn("mspx", "MSPX", "MSX", "MSX1 PAL · NTSC"),
  };
  return list;
}

std::vector<EmulatorInfo> const & emulators() { return all(); }

void setExtraEmulators(std::vector<EmulatorInfo> const & extra) {
  std::vector<EmulatorInfo> & list = all();
  list.resize(BUILT_IN);
  for (auto const & e : extra)
    if ((int)list.size() < BUILT_IN + MAX_EXTRA_EMULATORS && emulatorIndex(e.key) < 0) list.push_back(e);
}

int emulatorIndex(std::string const & key) {
  std::vector<EmulatorInfo> const & list = all();
  for (int i = 0; i < (int)list.size(); ++i)
    if (strcasecmp(list[i].key.c_str(), key.c_str()) == 0) return i;
  return -1;
}

const EmulatorInfo * findEmulator(std::string const & key) {
  int i = emulatorIndex(key);
  return i < 0 ? nullptr : &all()[i];
}

bool parseExtraEmulator(std::string const & value, EmulatorInfo & out) {
  std::vector<std::string> f = split(value, '|', true);
  out = EmulatorInfo();
  out.extra = true;
  for (char c : f[0]) {
    if (!isalnum((unsigned char)c) && c != '-' && c != '_') return false;
    out.key += (char)tolower((unsigned char)c);
  }
  if (out.key.empty() || out.key.size() > 32) return false;
  for (int i = 0; i < BUILT_IN; ++i)
    if (all()[i].key == out.key) return false;
  out.title = f.size() > 1 && !f[1].empty() ? f[1] : f[0];
  if (f.size() > 2) out.system = f[2];
  if (f.size() > 3) out.models = f[3];
  if (f.size() > 4) out.repo = f[4];
  if (f.size() > 5)
    for (auto const & file : split(f[5], ',', true)) {
      if (file.empty()) continue;
      size_t colon = file.find(':');
      std::string name = trim(file.substr(0, colon)),
                  suffix = colon == std::string::npos ? "" : trim(file.substr(colon + 1));
      if (!name.empty()) out.files.push_back({ name, suffix });
    }
  if (f.size() > 6) out.web = f[6];
  return true;
}
