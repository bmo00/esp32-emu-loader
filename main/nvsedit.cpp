#include "nvsedit.h"

#include <algorithm>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

static bool validName(std::string const & s) {
  if (s.empty() || s.size() > 15) return false;
  for (char c : s)
    if ((unsigned char)c < 0x21 || (unsigned char)c > 0x7E) return false;
  return true;
}

// The range of each number type, and whether it is signed
struct NumberType {
  const char * name;
  long long min, max;
};
static const NumberType NUMBERS[] = {
  { "u8", 0, 255 },         { "i8", -128, 127 },        { "u16", 0, 65535 },
  { "i16", -32768, 32767 }, { "u32", 0, 4294967295LL }, { "i32", -2147483648LL, 2147483647LL },
};

std::string nvsEditCheck(NvsEdit & e) {
  if (!validName(e.space)) return "space";
  if (!validName(e.key)) return "key";
  if (e.erase) return "";
  if (e.type == "str") {
    if (e.value.size() > 255 || e.value.find_first_of("\t\r\n") != std::string::npos) return "value";
    return "";
  }
  for (auto const & n : NUMBERS) {
    if (e.type != n.name) continue;
    const char * s = e.value.c_str();
    char * end = nullptr;
    errno = 0;
    long long v = strtoll(s, &end, 10);
    if (e.value.empty() || *end || errno || v < n.min || v > n.max) return "value";
    // printed by hand: the printf of the firmware (newlib nano) has no long long
    char text[16];
    if (v < 0)
      snprintf(text, sizeof(text), "%ld", (long)v);
    else
      snprintf(text, sizeof(text), "%lu", (unsigned long)v);
    e.value = text;
    return "";
  }
  return "type";
}

static std::vector<std::string> fields(std::string const & line) {
  std::vector<std::string> out;
  size_t start = 0;
  for (;;) {
    size_t tab = line.find('\t', start);
    out.push_back(line.substr(start, tab == std::string::npos ? std::string::npos : tab - start));
    if (tab == std::string::npos) return out;
    start = tab + 1;
  }
}

bool nvsEditsParse(std::string const & text, std::vector<NvsEdit> & out, std::string & bad) {
  size_t start = 0;
  while (start < text.size()) {
    size_t end = text.find('\n', start);
    std::string line = text.substr(start, end == std::string::npos ? std::string::npos : end - start);
    start = end == std::string::npos ? text.size() : end + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.empty()) continue;
    std::vector<std::string> p = fields(line);
    if (p.size() != 5 || (p[0] != "set" && p[0] != "erase")) {
      bad = "line";
      return false;
    }
    NvsEdit e = { p[0] == "erase", p[1], p[2], p[3], p[4] };
    bad = nvsEditCheck(e);
    if (!bad.empty()) return false;
    out.push_back(e);
  }
  return true;
}

std::vector<NvsEdit> nvsEditsRead(std::string const & path) {
  std::vector<NvsEdit> out;
  FILE * f = fopen(path.c_str(), "r");
  if (!f) return out;
  std::string text;
  char buf[512];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
  fclose(f);
  std::string bad;
  if (!nvsEditsParse(text, out, bad)) out.clear();  // a damaged file changes nothing
  return out;
}

static bool write(std::string const & path, std::vector<NvsEdit> const & edits) {
  if (edits.empty()) return remove(path.c_str()) == 0 || errno == ENOENT;
  std::string tmp = path + ".tmp";
  FILE * f = fopen(tmp.c_str(), "w");
  if (!f) return false;
  bool ok = true;
  for (auto const & e : edits)
    ok = ok && fprintf(f, "%s\t%s\t%s\t%s\t%s\n", e.erase ? "erase" : "set", e.space.c_str(), e.key.c_str(),
                       e.type.c_str(), e.value.c_str()) > 0;
  ok = fclose(f) == 0 && ok;
  remove(path.c_str());
  return ok && rename(tmp.c_str(), path.c_str()) == 0;
}

static bool sameKey(NvsEdit const & e, std::string const & space, std::string const & key) {
  return e.space == space && e.key == key;
}

bool nvsEditsAdd(std::string const & path, std::vector<NvsEdit> const & add) {
  std::vector<NvsEdit> edits = nvsEditsRead(path);
  for (auto const & e : add) {
    edits.erase(
        std::remove_if(edits.begin(), edits.end(), [&](NvsEdit const & x) { return sameKey(x, e.space, e.key); }),
        edits.end());
    edits.push_back(e);
  }
  return write(path, edits);
}

bool nvsEditsForget(std::string const & path, std::string const & space, std::string const & key) {
  std::vector<NvsEdit> edits = nvsEditsRead(path);
  if (!key.empty())
    edits.erase(std::remove_if(edits.begin(), edits.end(), [&](NvsEdit const & x) { return sameKey(x, space, key); }),
                edits.end());
  else
    edits.clear();
  return write(path, edits);
}

void nvsEditsOverlay(std::vector<NvsSetting> & settings, std::vector<NvsEdit> const & edits,
                     std::vector<bool> & pending) {
  pending.assign(settings.size(), false);
  for (auto const & e : edits) {
    auto at = std::find_if(settings.begin(), settings.end(),
                           [&](NvsSetting const & s) { return s.space == e.space && s.key == e.key; });
    if (at != settings.end()) {
      size_t i = at - settings.begin();
      if (e.erase) {
        // shown struck out until it is written, so it stays in the list
        pending[i] = true;
        at->value = "";
        at->type = "erase";
      } else {
        at->type = e.type;
        at->value = e.value;
        pending[i] = true;
      }
    } else if (!e.erase) {
      settings.push_back({ e.space, e.key, e.type, e.value });
      pending.push_back(true);
    }
  }
}
