#include "menu.h"
#include <stdio.h>
#include <strings.h>
#include <sys/stat.h>
#include <algorithm>

std::vector<int> visibleVersions(Emulator const & e, Filter filter, std::string const & keep,
                                 std::string const & pinned) {
  std::vector<int> v;
  bool passed = false;
  for (int i = 0; i < (int)e.versions.size(); ++i) {
    Version const & x = e.versions[i];
    bool ok = filter == FILTER_ALL || x.stage == STAGE_STABLE + FILTER_STABLE - filter;
    passed = passed || ok;
    if (ok || x.id == keep || x.id == pinned) v.push_back(i);
  }
  if (!passed) {
    v.clear();
    for (int i = 0; i < (int)e.versions.size(); ++i) v.push_back(i);
  }
  return v;
}

static int position(std::vector<int> const & visible, int current) {
  auto it = std::lower_bound(visible.begin(), visible.end(), current);
  return it == visible.end() ? (int)visible.size() - 1 : (int)(it - visible.begin());
}

int snapVersion(std::vector<int> const & visible, int current) {
  return visible.empty() ? current : visible[position(visible, current)];
}

int stepVersion(std::vector<int> const & visible, int current, int delta, bool wrap) {
  int n = visible.size();
  if (!n) return current;
  int p = position(visible, current) + delta;
  if (wrap) p = ((p % n) + n) % n;
  else p = std::max(0, std::min(n - 1, p));
  return visible[p];
}

static bool same(std::string const & a, std::string const & b) { return strcasecmp(a.c_str(), b.c_str()) == 0; }

bool findVersion(std::vector<Emulator> const & list, std::string const & spec, int & emulator, int & version) {
  size_t slash = spec.find('/');
  std::string key = spec.substr(0, slash);
  for (int i = 0; i < (int)list.size(); ++i) {
    if (!same(list[i].key, key)) continue;
    if (slash == std::string::npos) { emulator = i; version = -1; return true; }
    std::string rest = spec.substr(slash + 1);
    for (int j = 0; j < (int)list[i].versions.size(); ++j) {
      Version const & v = list[i].versions[j];
      if (same(v.id, spec) || same(v.version, rest)) { emulator = i; version = j; return true; }
    }
  }
  return false;
}

static std::string selectionPath(std::string const & key) { return SETTINGS_DIR "/" + key + "/selected"; }

void rememberVersion(std::string const & id) {
  mkdir(LOADER_DIR, 0777);
  mkdir(SETTINGS_DIR, 0777);
  mkdir((SETTINGS_DIR "/" + emulatorKey(id)).c_str(), 0777);
  FILE * f = fopen(selectionPath(emulatorKey(id)).c_str(), "wb");
  if (!f) return;
  fwrite(id.data(), 1, id.size(), f);
  fclose(f);
}

int rememberedVersion(Emulator const & e) {
  char id[80] = {0};
  FILE * f = fopen(selectionPath(e.key).c_str(), "rb");
  if (!f) return -1;
  size_t n = fread(id, 1, sizeof(id) - 1, f);
  fclose(f);
  for (int j = 0; j < (int)e.versions.size(); ++j)
    if (e.versions[j].id == std::string(id, n)) return j;
  return -1;
}
