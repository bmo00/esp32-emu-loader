#include "faultlog.h"

#include <stdio.h>
#include <stdlib.h>

#ifdef ESP_PLATFORM
#include "esp_ota_ops.h"
#include "esp_system.h"

#include "fault.h"
#include "logger.h"

void faultAtStart(const char * where) {
  char trace[360];
  if (!faultReport(trace, sizeof(trace))) return;
  LOG("fault: %s", trace);
  FaultInfo f;
  const esp_app_desc_t * app = esp_ota_get_app_description();
  f.version = app->version;
  char elf[17];
  for (int i = 0; i < 8; ++i) snprintf(elf + i * 2, 3, "%02x", app->app_elf_sha256[i]);
  f.elf = elf;
  f.where = where;
  f.reason = (int)esp_reset_reason();
  f.trace = trace;
  if (!faultSave(f)) LOG("fault: not written to %s", FAULT_FILE);
}
#endif

// One setting per line, "key=value", after a comment that says what the file is
std::string faultText(FaultInfo const & f) {
  return "# The last fault of the loader (the web page shows it, and deletes this file)\n"
         "version=" +
         f.version + "\nelf=" + f.elf + "\nwhere=" + f.where + "\nreason=" + std::to_string(f.reason) +
         "\ntrace=" + f.trace + "\ncount=" + std::to_string(f.count) + "\n";
}

bool faultParse(std::string const & text, FaultInfo & out) {
  out = FaultInfo();
  size_t p = 0;
  while (p < text.size()) {
    size_t e = text.find('\n', p);
    if (e == std::string::npos) e = text.size();
    std::string line = text.substr(p, e - p);
    p = e + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    size_t eq = line.find('=');
    if (line.empty() || line[0] == '#' || eq == std::string::npos) continue;
    std::string key = line.substr(0, eq), value = line.substr(eq + 1);
    if (key == "version")
      out.version = value;
    else if (key == "elf")
      out.elf = value;
    else if (key == "where")
      out.where = value;
    else if (key == "reason")
      out.reason = atoi(value.c_str());
    else if (key == "trace")
      out.trace = value;
    else if (key == "count")
      out.count = atoi(value.c_str());
  }
  return !out.trace.empty();
}

static std::string readFile(std::string const & path) {
  std::string s;
  FILE * f = fopen(path.c_str(), "rb");
  if (!f) return s;
  char b[128];
  size_t n;
  while ((n = fread(b, 1, sizeof(b), f)) > 0 && s.size() < 4096) s.append(b, n);
  fclose(f);
  return s;
}

bool faultLoad(FaultInfo & out, std::string const & path) { return faultParse(readFile(path), out); }

bool faultSave(FaultInfo f, std::string const & path) {
  FaultInfo before;
  f.count = (faultLoad(before, path) ? before.count : 0) + 1;
  FILE * file = fopen(path.c_str(), "wb");
  if (!file) return false;
  std::string text = faultText(f);
  bool ok = fwrite(text.data(), 1, text.size(), file) == text.size();
  return fclose(file) == 0 && ok;
}
