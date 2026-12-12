#include "manifest.h"

#include <ctype.h>
#include <map>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

namespace {

// Reads a JSON text and keeps every scalar by its path: "version", "builds/0/parts/1/path".
// Strings are unescaped (\uXXXX only below 0x80, enough for names, versions and paths).
class JsonPaths {
public:
  explicit JsonPaths(std::string const & text) : s(text) {}

  bool read() {
    space();
    if (!value("")) return false;
    space();
    return i == s.size();
  }

  std::map<std::string, std::string> values;

private:
  std::string const & s;
  size_t i = 0;
  int depth = 0;

  void space() {
    while (i < s.size() && isspace((unsigned char)s[i])) ++i;
  }

  static std::string join(std::string const & path, std::string const & part) {
    return path.empty() ? part : path + "/" + part;
  }

  bool string(std::string & out) {
    if (i >= s.size() || s[i] != '"') return false;
    for (++i; i < s.size(); ++i) {
      char c = s[i];
      if (c == '"') {
        ++i;
        return true;
      }
      if (c != '\\') {
        out += c;
        continue;
      }
      if (++i >= s.size()) return false;
      switch (s[i]) {
      case 'n': out += '\n'; break;
      case 't': out += '\t'; break;
      case 'r': out += '\r'; break;
      case 'b': out += '\b'; break;
      case 'f': out += '\f'; break;
      case 'u': {
        if (i + 4 >= s.size()) return false;
        unsigned code = strtoul(s.substr(i + 1, 4).c_str(), nullptr, 16);
        out += code < 0x80 ? (char)code : '?';
        i += 4;
        break;
      }
      default: out += s[i]; break;  // \" \\ \/
      }
    }
    return false;
  }

  bool value(std::string const & path) {
    if (i >= s.size() || ++depth > 16) return false;
    bool ok;
    char c = s[i];
    if (c == '{' || c == '[') {
      bool object = c == '{';
      ++i;
      space();
      ok = true;
      if (i < s.size() && s[i] == (object ? '}' : ']'))
        ++i;
      else
        for (int n = 0; ok; ++n) {
          std::string key = std::to_string(n);
          if (object) {
            key.clear();
            ok = string(key);
            space();
            ok = ok && i < s.size() && s[i++] == ':';
            space();
          }
          ok = ok && value(join(path, key));
          space();
          if (!ok || i >= s.size()) {
            ok = false;
            break;
          }
          if (s[i] == ',') {
            ++i;
            space();
          } else {
            ok = s[i++] == (object ? '}' : ']');
            break;
          }
        }
    } else if (c == '"') {
      std::string text;
      ok = string(text);
      values[path] = text;
    } else {
      size_t start = i;
      while (i < s.size() && (isalnum((unsigned char)s[i]) || strchr("+-.", s[i]))) ++i;
      ok = i > start;
      values[path] = s.substr(start, i - start);
    }
    --depth;
    return ok;
  }
};

}  // namespace

bool parseManifest(std::string const & json, WebManifest & out) {
  JsonPaths j(json);
  if (!j.read()) return false;
  auto get = [&](std::string const & path) {
    auto v = j.values.find(path);
    return v == j.values.end() ? std::string() : v->second;
  };
  out = WebManifest();
  out.name = get("name");
  out.version = get("version");
  if (out.version.empty()) return false;
  for (int b = 0; b < 8; ++b) {
    std::string build = "builds/" + std::to_string(b);
    if (strcasecmp(get(build + "/chipFamily").c_str(), "ESP32") != 0) continue;
    int parts = 0, chosen = -1;
    while (!get(build + "/parts/" + std::to_string(parts) + "/path").empty()) ++parts;
    for (int p = 0; p < parts; ++p) {
      uint32_t offset = strtoul(get(build + "/parts/" + std::to_string(p) + "/offset").c_str(), nullptr, 0);
      if (parts == 1 || offset == 0x10000) chosen = p;
    }
    if (chosen < 0) return false;
    std::string part = build + "/parts/" + std::to_string(chosen);
    out.path = get(part + "/path");
    out.offset = strtoul(get(part + "/offset").c_str(), nullptr, 0);
    return true;
  }
  return false;
}

std::string manifestFileUrl(std::string const & manifestUrl, std::string const & path) {
  std::string p = path.substr(0, path.find_first_of("?#"));
  if (p.compare(0, 8, "https://") == 0 || p.compare(0, 7, "http://") == 0) return p;
  size_t scheme = manifestUrl.find("://");
  if (scheme == std::string::npos) return "";
  std::string base = manifestUrl.substr(0, manifestUrl.find_first_of("?#"));
  size_t host = base.find('/', scheme + 3);
  if (host == std::string::npos) return base + (p[0] == '/' ? "" : "/") + p;  // https://example.com
  if (!p.empty() && p[0] == '/') return base.substr(0, host) + p;
  return base.substr(0, base.rfind('/') + 1) + p;
}
