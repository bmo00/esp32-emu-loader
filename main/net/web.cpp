#include "web.h"

#include <algorithm>
#include <dirent.h>
#include <errno.h>
#include <mutex>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>

#include "esp_heap_caps.h"
#include "esp_http_server.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "ff.h"
#include "nvsedit.h"
#include "nvsread.h"

#include "binfile.h"
#include "catalog.h"
#include "config.h"
#include "emulators.h"
#include "faultlog.h"
#include "files.h"
#include "fingerprint.h"
#include "github.h"
#include "logger.h"
#include "logos.h"
#include "screen.h"
#include "sdcard.h"
#include "sha256.h"
#include "stats.h"
#include "store.h"
#include "swap.h"
#include "text.h"
#include "update.h"
#include "updates.h"
#include "versions.h"
#include "zipedit.h"

// page.html, compressed when built (main/CMakeLists.txt)
extern const char PAGE_START[] asm("_binary_page_html_gz_start");
extern const char PAGE_END[] asm("_binary_page_html_gz_end");

static httpd_handle_t server = nullptr;
static Lang language = LANG_EN;
static std::string boardName;

void webSetBoard(std::string const & name) { boardName = name; }
static int psramKB = -1;
void webSetPsram(int kb) { psramKB = kb; }
static Config * settings = nullptr;
void webSetConfig(Config * c) { settings = c; }

static std::string updateRepo;
void webSetUpdateRepo(std::string const & repo) { updateRepo = repo; }
static std::mutex activityLock;
static Activity activity;
static std::recursive_mutex card;
static const int CHUNK = 4096;
// A piece of a transfer, reserved only while a request needs it: the memory is for TLS otherwise
struct Piece {
  char * data = (char *)malloc(CHUNK);
  ~Piece() { free(data); }
};

void cardLock() { card.lock(); }
void cardUnlock() { card.unlock(); }

static int cardKHz = 19000;
static int remounts = 0;

// The card can stop answering while WiFi sends (seen on a TTGO VGA32 during downloads): it is
// mounted again. Called with the card locked.
static bool remount(const char * why) {
  ++remounts;
  sdUnmount();
  vTaskDelay(pdMS_TO_TICKS(100));
  bool ok = sdMount(cardKHz);
  LOG("web: card mounted again (%s, %d times): %s", why, remounts, ok ? "ok" : "FAILED");
  return ok;
}

// Checked before each request: a card that stopped answering is mounted again
static void cardCheck() {
  struct stat st;
  if (stat(LOADER_DIR, &st) != 0) remount("not answering");
}

static void event(NStr what, std::string const & name) {
  std::lock_guard<std::mutex> g(activityLock);
  activity.events.push_back({ what, name });
  if (activity.events.size() > 3) activity.events.erase(activity.events.begin());
  ++activity.serial;
}

static void working(NStr doing, std::string const & name, uint32_t done, uint32_t total) {
  std::lock_guard<std::mutex> g(activityLock);
  if (doing != activity.doing || name != activity.name) activity.startedMs = esp_timer_get_time() / 1000;
  activity.doing = doing;
  activity.name = name;
  activity.done = done;
  activity.total = total;
  ++activity.serial;
}

Activity webActivity() {
  std::lock_guard<std::mutex> g(activityLock);
  return activity;
}

static std::string query(httpd_req_t * r, const char * key) {
  size_t n = httpd_req_get_url_query_len(r);
  if (!n) return "";
  std::string q(n + 1, 0), v(n + 1, 0);
  if (httpd_req_get_url_query_str(r, &q[0], n + 1) != ESP_OK) return "";
  if (httpd_query_key_value(q.c_str(), key, &v[0], n + 1) != ESP_OK) return "";
  return urlDecode(v.c_str());
}

static esp_err_t json(httpd_req_t * r, std::string const & body, const char * status = "200 OK") {
  httpd_resp_set_status(r, status);
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  return httpd_resp_send(r, body.data(), body.size());
}

static esp_err_t error(httpd_req_t * r, const char * status, const char * code) {
  return json(r, std::string("{\"error\":\"") + code + "\"}", status);
}

static std::string baseName(std::string const & p) { return p.substr(p.rfind('/') + 1); }

static bool exists(std::string const & p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0;
}

static void space(uint64_t & freeBytes, uint64_t & total) {
  FATFS * fs;
  DWORD clusters;
  freeBytes = total = 0;
  if (f_getfree("0:", &clusters, &fs) != FR_OK) return;
  uint64_t cluster = (uint64_t)fs->csize * 512;
  freeBytes = clusters * cluster;
  total = (uint64_t)(fs->n_fatent - 2) * cluster;
}

static esp_err_t page(httpd_req_t * r) {
  httpd_resp_set_type(r, "text/html; charset=utf-8");
  httpd_resp_set_hdr(r, "Content-Encoding", "gzip");
  return httpd_resp_send(r, PAGE_START, PAGE_END - PAGE_START);
}

static esp_err_t info(httpd_req_t * r) {
  uint64_t freeBytes, total;
  cardLock();
  cardCheck();
  space(freeBytes, total);
  cardUnlock();
  // the network: joined (its name and signal) or the own one of the board
  wifi_mode_t mode = WIFI_MODE_NULL;
  esp_wifi_get_mode(&mode);
  std::string network;
  wifi_ap_record_t ap;
  if (mode == WIFI_MODE_AP) {
    wifi_config_t c;
    if (esp_wifi_get_config(WIFI_IF_AP, &c) == ESP_OK)
      network = "{\"ap\":true,\"ssid\":" + jsonString((const char *)c.ap.ssid) + "}";
  } else if (esp_wifi_sta_get_ap_info(&ap) == ESP_OK)
    network = "{\"ap\":false,\"ssid\":" + jsonString((const char *)ap.ssid) + ",\"rssi\":" + decimal(ap.rssi) + "}";
  // what is loaded in the emulator slot
  cardLock();
  std::string loaded = loadedId();
  int shots = 0;
  if (DIR * d = opendir(LOADER_DIR "/screenshots")) {
    while (dirent * e = readdir(d))
      if (e->d_name[0] != '.') ++shots;
    closedir(d);
  }
  cardUnlock();
  std::string s =
      "{\"version\":" + jsonString(esp_ota_get_app_description()->version) + ",\"board\":" + jsonString(boardName) +
      ",\"psram\":" + decimal(psramKB) + ",\"network\":" + (network.empty() ? std::string("null") : network) +
      ",\"loaded\":" + jsonString(loaded) + ",\"shots\":" + decimal(shots) + ",\"lang\":\"" + LANG_CODE[language] +
      "\",\"free\":" + decimal(freeBytes) + ",\"total\":" + decimal(total) + ",\"emulators\":[";
  for (size_t i = 0; i < emulators().size(); ++i)
    s += std::string(i ? "," : "") + "{\"key\":" + jsonString(emulators()[i].key) +
         ",\"title\":" + jsonString(emulators()[i].title) + "}";
  return json(r, s + "]}");
}

// What the menu knows of an image: its version (from the fingerprint database when it is there),
// kind, fingerprint, where it is published, the version an update file updates, loaded, PSRAM
static std::string described(Version const * v, std::string const & loaded) {
  if (!v) return "";
  std::string shown = v->shown();
  bool psram = v->features > 0 && (v->features & FEATURE_NEEDS_PSRAM) && psramKB == 0;
  return ",\"v\":" + jsonString(shown) + ",\"stage\":" + decimal(v->stage) + ",\"check\":" + decimal(v->check) +
         ",\"origin\":" + decimal(v->origin) + (v->date ? ",\"date\":" + decimal(v->date) : std::string()) +
         (v->app() ? std::string(",\"upg\":true") : std::string()) + (v->id == loaded ? ",\"loaded\":true" : "") +
         (psram ? ",\"psram\":true" : "");
}

static esp_err_t list(httpd_req_t * r) {
  std::string emu = query(r, "emu");
  cardLock();
  cardCheck();
  std::vector<FileInfo> files = listFirmwares(emu);
  // the catalogue of the menu, with the fingerprints it cached: of that emulator alone (the whole card
  // took 3.5 s for each list of the page)
  std::vector<Emulator> catalog = scanCatalog(emu);
  loadFingerprints(catalog);
  std::string loaded = loadedId();
  cardUnlock();
  auto find = [&](std::string const & rel, std::string const & entry) -> Version const * {
    std::string path = FIRMWARES_DIR "/" + rel;
    for (auto const & e : catalog)
      for (auto const & v : e.versions)
        if (v.path == path && v.entry == entry) return &v;
    return nullptr;
  };
  std::string s = "[";
  for (size_t i = 0; i < files.size(); ++i) {
    s += std::string(i ? "," : "") + "{\"path\":" + jsonString(files[i].path) + ",\"size\":" + decimal(files[i].size) +
         ",\"time\":" + decimal(files[i].time) + described(find(files[i].path, ""), loaded);
    // the entries of a zip, as a subtree
    std::vector<ZipEntry> entries;
    std::string const & p = files[i].path;
    if (endsWithNoCase(p, ".zip")) {
      cardLock();
      bool ok = zipEntries(FIRMWARES_DIR "/" + p, entries);
      cardUnlock();
      if (ok) {
        s += ",\"entries\":[";
        for (size_t k = 0; k < entries.size(); ++k)
          s += std::string(k ? "," : "") + "{\"name\":" + jsonString(entries[k].name) +
               ",\"size\":" + decimal(entries[k].size) + ",\"ok\":" + (zipSupported(entries[k]) ? "true" : "false") +
               described(find(p, entries[k].name), loaded) + "}";
        s += "]";
      }
    }
    s += "}";
  }
  return json(r, s + "]");
}

// Writes the body of the request to a file. ESP_OK when complete; otherwise the answer was sent or
// the connection is to be closed, and the file is removed.
// CRC32 of a file on the card, read back; mounted again if the card stops answering
static bool cardCrc(std::string const & path, uint32_t & crc) {
  Piece piece;
  char * buffer = piece.data;
  if (!buffer) return false;
  for (int attempt = 0; attempt < 3; ++attempt) {
    FILE * f = fopen(path.c_str(), "rb");
    crc = 0;
    size_t n;
    bool ok = f != nullptr;
    while (ok && (n = fread(buffer, 1, CHUNK, f)) > 0) crc = crc32Update(crc, buffer, n);
    if (f) {
      ok = ok && !ferror(f);
      fclose(f);
    }
    if (ok) return true;
    remount("read back");
  }
  return false;
}

static std::string hex(uint32_t v) {
  char t[9];
  snprintf(t, sizeof(t), "%08x", (unsigned)v);
  return t;
}

static esp_err_t receive(httpd_req_t * r, std::string const & part, std::string const & name,
                         NStr doing = N_RECEIVING) {
  Piece piece;
  char * buffer = piece.data;
  if (!buffer) {
    error(r, "500 Internal Server Error", "memory");
    return ESP_ERR_INVALID_STATE;
  }
  uint64_t freeBytes, total;
  space(freeBytes, total);
  if (r->content_len + 65536 > freeBytes) {
    error(r, "507 Insufficient Storage", "space");
    return ESP_ERR_INVALID_STATE;
  }
  FILE * f = fopen(part.c_str(), "wb");
  if (!f) {
    error(r, "500 Internal Server Error", "write");
    return ESP_ERR_INVALID_STATE;
  }
  LOG("web: receiving %s, %u bytes", name.c_str(), (unsigned)r->content_len);
  size_t left = r->content_len;
  uint32_t received = 0;  // CRC32 of what came over the network
  int timeouts = 0, writeRetries = 0;
  bool ok = true;
  working(doing, name, 0, r->content_len);
  while (left > 0) {
    int n = httpd_req_recv(r, buffer, std::min<size_t>(left, CHUNK));
    if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 5) continue;
    if (n <= 0) {
      ok = false;
      break;
    }
    if (fwrite(buffer, 1, n, f) != (size_t)n) {
      // the card stopped answering: mounted again, and the piece written again at its place
      long at = r->content_len - left;
      fclose(f);
      LOG("web: write error at %ld", at);
      if (++writeRetries > 3 || !remount("write error") || !(f = fopen(part.c_str(), "r+b")) ||
          fseek(f, at, SEEK_SET) != 0 || fwrite(buffer, 1, n, f) != (size_t)n) {
        if (f) fclose(f);
        f = nullptr;
        ok = false;
        break;
      }
    }
    received = crc32Update(received, buffer, n);
    timeouts = 0;
    left -= n;
    working(doing, name, r->content_len - left, r->content_len);
  }
  if (f) ok = fclose(f) == 0 && ok;
  working(ok ? N_CHECKING : N_COUNT, name, 0, 0);  // the card read back: it takes a moment
  if (ok) {
    // the CRC32 the page computed, what arrived, and what the card holds now must be the same
    std::string want = query(r, "crc");
    uint32_t stored = 0;
    const char * bad = nullptr;
    if (!want.empty() && strtoul(want.c_str(), nullptr, 16) != received)
      bad = "crc_net";
    else if (!cardCrc(part, stored) || stored != received)
      bad = "crc_card";
    LOG("web: %s CRC32 page %s, received %s, on the card %s", name.c_str(), want.empty() ? "-" : want.c_str(),
        hex(received).c_str(), hex(stored).c_str());
    if (!bad) return ESP_OK;  // the caller says when it is done (working N_COUNT)
    working(N_COUNT, "", 0, 0);
    remove(part.c_str());
    event(N_REJECTED, name);
    json(r,
         std::string("{\"error\":\"") + bad + "\",\"received\":\"" + hex(received) + "\",\"card\":\"" + hex(stored) +
             "\"}",
         "422 Unprocessable Entity");
    return ESP_ERR_INVALID_STATE;
  }
  remove(part.c_str());
  event(N_REJECTED, name);
  LOG("web: %s not received", name.c_str());
  if (left > 0) return ESP_FAIL;  // closes the connection
  error(r, "500 Internal Server Error", "write");
  return ESP_ERR_INVALID_STATE;  // answered
}

static esp_err_t upload(httpd_req_t * r) {
  std::string rel = query(r, "path"), path = firmwarePath(rel, true), name = baseName(rel);
  if (path.empty()) return error(r, "400 Bad Request", "path");
  bool replace = query(r, "replace") == "1";
  long mtime = atol(query(r, "mtime").c_str());
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  if (exists(path) && !replace) return error(r, "409 Conflict", "exists");
  std::string part = path + UPLOAD_SUFFIX;
  if (!makeParents(path)) return error(r, "500 Internal Server Error", "write");
  esp_err_t e = receive(r, part, name);
  if (e != ESP_OK) {
    removeEmptyParents(path);
    return e == ESP_FAIL ? ESP_FAIL : ESP_OK;
  }
  Content c = checkContent(part, name);
  if (c != CONTENT_OK) {
    working(N_COUNT, "", 0, 0);
    remove(part.c_str());
    removeEmptyParents(path);
    event(N_REJECTED, name);
    LOG("web: %s rejected, content %d", rel.c_str(), (int)c);
    return error(r, "422 Unprocessable Entity", c == CONTENT_NO_BIN_IN_ZIP ? "zip" : "content");
  }
  // the loader notices replaced files by size and date: the date of the original file is kept
  if (mtime > 0) {
    struct utimbuf t = { mtime, mtime };
    utime(part.c_str(), &t);
  }
  remove(path.c_str());
  if (rename(part.c_str(), path.c_str()) != 0) {
    working(N_COUNT, "", 0, 0);
    return error(r, "500 Internal Server Error", "write");
  }
  event(N_RECEIVED, name);
  LOG("web: %s received", rel.c_str());
  // its fingerprint now, so the page and the menu know what it is (zips: the menu does it)
  if (endsWithNoCase(name, ".bin") || endsWithNoCase(name, ".upg")) fingerprintFile(rel.substr(0, rel.find('/')), path);
  working(N_COUNT, "", 0, 0);
  return json(r, "{}");
}

static void restartSoon() {
  std::lock_guard<std::mutex> g(activityLock);
  activity.restart = true;
  ++activity.serial;
}

// loader-<v>.bin, checked whole before anything is replaced
// the answer to a loader image received (installSystem), and what follows
static esp_err_t systemAnswer(httpd_req_t * r, SystemResult res, AppInfo const & app) {
  switch (res) {
  case SYSTEM_REJECTED:
    event(N_REJECTED, app.project.empty() ? std::string("update") : app.project + " " + app.version);
    return error(r, "422 Unprocessable Entity", app.project.empty() ? "content" : "project");
  case SYSTEM_FAILED: event(N_LOADER_FAILED, app.version); return error(r, "500 Internal Server Error", "write");
  case SYSTEM_SAVED:
  default:
    // the menu installs it and comes back here: the page waits for the new version
    event(N_LOADER_UPDATED, app.version);
    json(r, std::string("{\"kind\":\"loader\",\"version\":") + jsonString(app.version) + "}");
    restartSoon();
    return ESP_OK;
  }
}

static esp_err_t updateApp(httpd_req_t * r) {
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  std::string part = LOADER_DIR "/update" UPLOAD_SUFFIX;
  // what the page says it sends, only for the screen: the image itself is checked below
  std::string shown = query(r, "version").substr(0, 32);
  esp_err_t e =
      receive(r, part, shown.empty() ? std::string("update") : shown, shown.empty() ? N_RECEIVING : N_RECEIVING_LOADER);
  if (e != ESP_OK) return e == ESP_FAIL ? ESP_FAIL : ESP_OK;
  long mtime = atol(query(r, "mtime").c_str());
  if (mtime > 0) {
    struct utimbuf t = { mtime, mtime };
    utime(part.c_str(), &t);
  }
  AppInfo app;
  working(N_UPDATING, shown, 0, 0);
  SystemResult res = installSystem(part, app);
  working(N_COUNT, "", 0, 0);
  return systemAnswer(r, res, app);
}

// Deletes (newName empty) or renames an entry of a zip, through a new copy of the zip
static esp_err_t rewriteZip(httpd_req_t * r, std::string const & path, std::string const & entry,
                            std::string const & newName) {
  struct stat st;
  if (stat(path.c_str(), &st) != 0) return error(r, "404 Not Found", "missing");
  uint64_t freeBytes, total;
  space(freeBytes, total);
  if ((uint64_t)st.st_size + 65536 > freeBytes) return error(r, "507 Insufficient Storage", "space");
  std::string tmp = path + UPLOAD_SUFFIX, name = baseName(path);
  LOG("web: %s %s in %s%s%s", newName.empty() ? "deleting" : "renaming", entry.c_str(), path.c_str(),
      newName.empty() ? "" : " to ", newName.c_str());
  working(N_REWRITING, name, 0, 100);
  bool ok = zipRewrite(path, entry, newName, tmp, [&](int pc) { working(N_REWRITING, name, pc, 100); });
  working(N_COUNT, "", 0, 0);
  if (!ok) {
    remove(tmp.c_str());
    return error(r, "422 Unprocessable Entity", "zipedit");
  }
  std::vector<ZipEntry> left;
  bool empty = zipEntries(tmp, left) && left.empty();
  remove(path.c_str());
  if (empty) {  // nothing left in it
    remove(tmp.c_str());
    removeEmptyParents(path);
  } else if (rename(tmp.c_str(), path.c_str()) != 0)
    return error(r, "500 Internal Server Error", "write");
  event(newName.empty() ? N_DELETED : N_RENAMED, baseName(newName.empty() ? entry : newName));
  return json(r, "{}");
}

static esp_err_t erase(httpd_req_t * r) {
  std::string rel = query(r, "path"), path = firmwarePath(rel, false), entry = query(r, "entry");
  if (path.empty()) return error(r, "400 Bad Request", "path");
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  if (!entry.empty()) return rewriteZip(r, path, entry, "");
  if (remove(path.c_str()) != 0) return error(r, "404 Not Found", "missing");
  removeEmptyParents(path);
  event(N_DELETED, baseName(rel));
  LOG("web: %s deleted", rel.c_str());
  return json(r, "{}");
}

static esp_err_t move(httpd_req_t * r) {
  std::string rel = query(r, "path"), path = firmwarePath(rel, false);
  std::string to = query(r, "to"), target = firmwarePath(to, false), entry = query(r, "entry");
  if (!entry.empty()) {  // to: the new name inside the zip
    if (path.empty() || !zipEntryName(to)) return error(r, "400 Bad Request", "path");
    std::lock_guard<std::recursive_mutex> g(card);
    cardCheck();
    return rewriteZip(r, path, entry, to);
  }
  if (path.empty() || target.empty()) return error(r, "400 Bad Request", "path");
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  if (!exists(path)) return error(r, "404 Not Found", "missing");
  if (exists(target)) return error(r, "409 Conflict", "exists");
  if (!makeParents(target) || rename(path.c_str(), target.c_str()) != 0) {
    removeEmptyParents(target);
    return error(r, "500 Internal Server Error", "write");
  }
  removeEmptyParents(path);
  event(N_RENAMED, baseName(to));
  LOG("web: %s renamed to %s", rel.c_str(), to.c_str());
  return json(r, "{}");
}

// A file, or the data of an entry of a zip as it is stored: decompressing needs about 44 KB in one
// piece, more than this app has, so the page decompresses it (headers X-Zip-Method, X-Zip-Size,
// X-Zip-Crc) and checks its CRC32.
static esp_err_t download(httpd_req_t * r) {
  Piece piece;
  char * buffer = piece.data;
  if (!buffer) return error(r, "500 Internal Server Error", "memory");
  std::string rel = query(r, "path"), path = firmwarePath(rel, false), entry = query(r, "entry");
  if (path.empty()) return error(r, "400 Bad Request", "path");
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  uint32_t start = 0, length = 0;
  char method[8], size[16], crc[16];
  if (!entry.empty()) {
    ZipData d;
    if (!zipData(path, entry, d)) return error(r, "404 Not Found", "missing");
    start = d.start;
    length = d.compressed;
    snprintf(method, sizeof(method), "%u", (unsigned)d.method);
    snprintf(size, sizeof(size), "%u", (unsigned)d.size);
    snprintf(crc, sizeof(crc), "%08x", (unsigned)d.crc);
    httpd_resp_set_hdr(r, "X-Zip-Method", method);
    httpd_resp_set_hdr(r, "X-Zip-Size", size);
    httpd_resp_set_hdr(r, "X-Zip-Crc", crc);
  } else {
    struct stat st;
    if (stat(path.c_str(), &st) != 0) return error(r, "404 Not Found", "missing");
    length = st.st_size;
  }
  FILE * f = fopen(path.c_str(), "rb");
  if (!f) return error(r, "404 Not Found", "missing");
  std::string name = baseName(entry.empty() ? rel : entry), disposition = "attachment; filename=\"";
  for (char c : name) disposition += c == '"' ? '_' : c;
  disposition += "\"";
  httpd_resp_set_type(r, "application/octet-stream");
  httpd_resp_set_hdr(r, "Content-Disposition", disposition.c_str());
  LOG("web: sending %s%s%s, %u bytes, %u bytes free", rel.c_str(), entry.empty() ? "" : " : ", entry.c_str(),
      (unsigned)length, (unsigned)esp_get_free_heap_size());
  esp_err_t e = ESP_OK;
  uint32_t sent = 0, shown = 0;
  int retries = 0;
  bool positioned = false;
  while (e == ESP_OK && sent < length) {
    uint32_t n = std::min<uint32_t>(CHUNK, length - sent);
    if (!positioned) positioned = fseek(f, start + sent, SEEK_SET) == 0;
    if (!positioned || fread(buffer, 1, n, f) != n) {
      // the card stopped answering: mounted again, and the file read again from where it was
      LOG("web: read error at %u", (unsigned)sent);
      fclose(f);
      f = nullptr;
      positioned = false;
      if (++retries > 3 || !remount("read error") || !(f = fopen(path.c_str(), "rb"))) {
        e = ESP_FAIL;
        break;
      }
      continue;
    }
    e = httpd_resp_send_chunk(r, buffer, n);
    if (e != ESP_OK) {
      LOG("web: send error 0x%x at %u, %u bytes free", (unsigned)e, (unsigned)sent, (unsigned)esp_get_free_heap_size());
      break;
    }
    sent += n;
    if (sent - shown >= 65536 || sent == length) {
      working(N_SENDING, name, sent, length);
      shown = sent;
    }
  }
  if (f) fclose(f);
  working(N_COUNT, "", 0, 0);
  if (e != ESP_OK) return ESP_FAIL;
  LOG("web: %s sent, lowest free memory %u bytes", name.c_str(),
      (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_8BIT));
  event(N_SENT, name);
  return httpd_resp_send_chunk(r, nullptr, 0);
}

// POST: the log files are deleted (a new one starts with the next message)
static esp_err_t clearLog(httpd_req_t * r) {
  {
    std::lock_guard<std::recursive_mutex> g(card);
    cardCheck();
    remove(SD_ROOT "/loader.old.log");
    remove(SD_ROOT "/loader.log");
  }
  LOG("web: log cleared");
  return json(r, "{}");
}

static esp_err_t sendLog(httpd_req_t * r) {
  Piece piece;
  char * buffer = piece.data;
  if (!buffer) return error(r, "500 Internal Server Error", "memory");
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  httpd_resp_set_type(r, "text/plain; charset=utf-8");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  for (const char * name : { SD_ROOT "/loader.old.log", SD_ROOT "/loader.log" }) {
    FILE * f = fopen(name, "rb");
    if (!f) continue;
    size_t n;
    while ((n = fread(buffer, 1, CHUNK, f)) > 0)
      if (httpd_resp_send_chunk(r, buffer, n) != ESP_OK) {
        fclose(f);
        return ESP_FAIL;
      }
    fclose(f);
  }
  return httpd_resp_send_chunk(r, nullptr, 0);
}

static bool validRepo(std::string const & r) {
  size_t slash = r.find('/');
  if (slash == std::string::npos || slash == 0 || slash + 1 == r.size() || r.size() > 100) return false;
  for (size_t i = 0; i < r.size(); ++i)
    if (i != slash && !isalnum((unsigned char)r[i]) && !strchr("._-", r[i])) return false;
  return true;
}

static std::string statsJson(HttpsStats const & s) {
  return "{\"status\":" + decimal(s.status) + ",\"bytes\":" + decimal(s.bytes) + ",\"ms\":" + decimal(s.ms) +
         ",\"lowest_free\":" + decimal(s.lowestFree) + ",\"lowest_internal\":" + decimal(s.lowestInternal) +
         ",\"lowest_block\":" + decimal(s.lowestBlock) + "}";
}

// Updates from GitHub, phase 1: whether HTTPS fits on the board. Lists the releases of a
// repository, downloads one file (the first whose name contains 'asset') checking its SHA-256
// against the one GitHub gives, and with save=1 also writes it to the card, reads it back and
// deletes it. Answers with times, speed and the lowest free memory.
static esp_err_t githubTest(httpd_req_t * r) {
  std::string repo = query(r, "repo"), want = query(r, "asset");
  if (repo.empty()) repo = updateRepo;
  if (want.empty()) want = ".bin";
  bool save = query(r, "save") == "1";
  int count = atoi(query(r, "count").c_str());
  if (count < 1 || count > 10) count = 3;
  if (!validRepo(repo)) return error(r, "400 Bad Request", "repo");
  std::string out;
  uint32_t before = esp_get_free_heap_size();
  LOG("github test: %s, %u bytes free", repo.c_str(), (unsigned)before);
  runWithTlsStack([&]() {
    int64_t t = esp_timer_get_time();
    bool clock = githubClock(15000);
    int clockMs = (esp_timer_get_time() - t) / 1000;
    out = "{\"repo\":" + jsonString(repo) + ",\"free_before\":" + decimal(before) +
          ",\"clock\":" + (clock ? "true" : "false") + ",\"clock_ms\":" + decimal(clockMs);
    if (!clock) {
      out += ",\"error\":\"clock\"}";
      return;
    }
    std::vector<Release> releases;
    HttpsStats api;
    std::string err;
    bool listed = githubReleases(repo, count, releases, api, err);
    out += ",\"api\":" + statsJson(api) + ",\"releases\":[";
    for (size_t i = 0; i < releases.size(); ++i)
      out += std::string(i ? "," : "") + "{\"tag\":" + jsonString(releases[i].tag) +
             ",\"prerelease\":" + (releases[i].prerelease ? "true" : "false") +
             ",\"assets\":" + decimal(releases[i].assets.size()) + "}";
    out += "]";
    LOG("github test: releases %s, %d found, %d ms, lowest free %u", listed ? "ok" : err.c_str(), (int)releases.size(),
        api.ms, (unsigned)api.lowestFree);
    if (!listed) {
      out += ",\"error\":" + jsonString("releases: " + err) + "}";
      return;
    }
    ReleaseAsset const * asset = nullptr;
    for (auto const & rel : releases)
      for (auto const & a : rel.assets)
        if (!asset && !rel.draft && a.name.find(want) != std::string::npos) asset = &a;
    if (!asset) {
      out += ",\"error\":\"no asset\"}";
      return;
    }
    // download: SHA-256 and CRC32 of what arrives, and the file on the card with save=1
    Sha256 sha;
    uint32_t crc = 0;
    FILE * f = nullptr;
    std::string part = LOADER_DIR "/github" UPLOAD_SUFFIX;
    if (save) {
      cardLock();
      f = fopen(part.c_str(), "wb");
      cardUnlock();
    }
    HttpsStats dl;
    bool written = true;
    bool got = httpsGet(
        asset->url, "application/octet-stream",
        [&](const uint8_t * d, size_t n) {
          sha.update(d, n);
          crc = crc32Update(crc, d, n);
          if (f) {
            cardLock();
            written = fwrite(d, 1, n, f) == n && written;
            cardUnlock();
          }
          working(N_DOWNLOADING, asset->name, dl.bytes, asset->size);
          return true;
        },
        dl, err);
    working(N_COUNT, "", 0, 0);
    uint8_t digest[32];
    sha.final(digest);
    char hexDigest[65];
    for (int i = 0; i < 32; ++i) snprintf(hexDigest + i * 2, 3, "%02x", digest[i]);
    bool shaOk = !asset->sha256.empty() && asset->sha256 == hexDigest;
    uint32_t stored = 0;
    bool readBack = false;
    if (f) {
      cardLock();
      written = fclose(f) == 0 && written;
      readBack = written && cardCrc(part, stored) && stored == crc;
      remove(part.c_str());
      cardUnlock();
    }
    int kbs = dl.ms ? (int)((uint64_t)dl.bytes * 1000 / 1024 / dl.ms) : 0;
    out += ",\"asset\":" + jsonString(asset->name) + ",\"size\":" + decimal(asset->size) +
           ",\"download\":" + statsJson(dl) + ",\"kb_per_s\":" + decimal(kbs) + ",\"sha256\":\"" + hexDigest +
           "\",\"sha256_github\":" + jsonString(asset->sha256) + ",\"sha256_ok\":" + (shaOk ? "true" : "false");
    if (save) out += std::string(",\"saved_and_read_back\":") + (readBack ? "true" : "false");
    if (!got) out += ",\"error\":" + jsonString("download: " + err);
    out += "}";
    LOG("github test: %s %s, %u bytes in %d ms (%d KB/s), sha256 %s, lowest free %u, lowest block %u",
        asset->name.c_str(), got ? "downloaded" : err.c_str(), (unsigned)dl.bytes, dl.ms, kbs,
        shaOk                   ? "ok"
        : asset->sha256.empty() ? "not given"
                                : "WRONG",
        (unsigned)dl.lowestFree, (unsigned)dl.lowestBlock);
  });
  return json(r, out);
}

// The versions found, sent a piece at a time from the list itself: without PSRAM, a copy of the list
// and the whole answer in one text did not always fit (and the loader stopped)
static esp_err_t sendOffers(httpd_req_t * r) {
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  bool running = updatesState() == SCAN_RUNNING, ok = true;
  auto send = [&](std::string const & s) { ok = ok && httpd_resp_send_chunk(r, s.data(), s.size()) == ESP_OK; };
  auto offer = [](size_t i, Offer const & o) {
    return std::string(i ? "," : "") + "{\"id\":" + decimal(i) + ",\"target\":" + jsonString(targetKey(o.target)) +
           ",\"repo\":" + jsonString(o.repo) + ",\"tag\":" + jsonString(o.tag) +
           ",\"version\":" + jsonString(o.version) + ",\"asset\":" + jsonString(o.file) +
           ",\"size\":" + decimal(o.size) + ",\"date\":" + jsonString(o.published) +
           ",\"prerelease\":" + (o.prerelease ? "true" : "false") + ",\"web\":" + (o.url.empty() ? "false" : "true") +
           ",\"sha256\":" + (o.sha256.empty() ? "false" : "true") + ",\"state\":\"" + OFFER_STATE_KEY[o.state] +
           "\",\"fit\":" + decimal(o.fit) + "}";
  };
  // while a search runs: only its steps
  updatesVisit([&](ScanResult const & res) {
    send("{\"running\":" + std::string(running ? "true" : "false") + ",\"fresh\":" + decimal(running ? 0 : res.fresh) +
         ",\"partial\":" + (!running && res.partial ? "true" : "false") + ",\"offers\":[");
    if (!running)
      for (size_t i = 0; i < res.offers.size() && ok; ++i) send(offer(i, res.offers[i]));
    send("],\"errors\":[");
    if (!running)
      for (size_t i = 0; i < res.errors.size() && ok; ++i) send(std::string(i ? "," : "") + jsonString(res.errors[i]));
  });
  // the steps of the search running (or of the last one)
  static const char * const STEP_KEY[] = { "waiting", "working", "done", "failed" };
  send("],\"steps\":[");
  std::vector<ScanStep> steps = updatesSteps();
  for (size_t i = 0; i < steps.size() && ok; ++i)
    send(std::string(i ? "," : "") + "{\"what\":" +
         jsonString(steps[i].kind == TARGET_CLOCK  ? "clock"
                    : steps[i].kind == TARGET_LIST ? "list"
                                                   : targetKey(steps[i].kind)) +
         ",\"repo\":" + jsonString(steps[i].repo) + ",\"state\":\"" + STEP_KEY[steps[i].state] +
         "\",\"bytes\":" + decimal(steps[i].bytes) + ",\"offers\":" + decimal(steps[i].offers) +
         ",\"fresh\":" + decimal(steps[i].fresh) + "}");
  send("]}");
  if (!ok) return ESP_FAIL;
  return httpd_resp_send_chunk(r, nullptr, 0);
}

static esp_err_t versionsScan(httpd_req_t * r) {
  // peek=1: what was found already (and the steps of a search running), without searching
  if (query(r, "peek") == "1") return sendOffers(r);
  // a search of the loader alone does not count as one of everything
  if (query(r, "cached") != "1" || updatesState() == SCAN_NONE || updatesPartial()) updatesScan();
  // start=1: answers at once; the page follows the search with peek=1
  if (query(r, "start") == "1") return sendOffers(r);
  while (updatesState() == SCAN_RUNNING) vTaskDelay(pdMS_TO_TICKS(200));
  return sendOffers(r);
}

static esp_err_t versionsGet(httpd_req_t * r) {
  std::string id = query(r, "id");
  if (id.empty() || updatesState() == SCAN_RUNNING) return error(r, "400 Bad Request", "id");
  size_t index = strtoul(id.c_str(), nullptr, 10);
  std::string name, version, err;
  {
    // only what is needed: the whole list stays out of the memory left for TLS
    Offer o;
    if (!updatesOffer(index, o)) return error(r, "404 Not Found", "missing");
    name = o.file;
    version = o.version;
  }
  GetResult got = updatesGet(
      index, [&](uint32_t done, uint32_t total) { working(N_DOWNLOADING, name, done, total); }, err,
      [&](NStr s) { working(s, name, 0, 0); });
  working(N_COUNT, "", 0, 0);
  switch (got) {
  case GET_SAVED: event(N_RECEIVED, name); return json(r, "{\"done\":\"saved\"}");
  case GET_UPDATE_SAVED:
    event(N_LOADER_UPDATED, version);
    json(r, "{\"done\":\"update\"}");
    restartSoon();
    return ESP_OK;
  default:
    event(N_REJECTED, name);
    return error(r, "500 Internal Server Error",
                 err == "sha256"    ? "sha256"
                 : err == "content" ? "content"
                                    : "download");
  }
}

// The whole card, for the explorer of the page (files.h, sdPath): GET op=list&dir=D, op=get&path=P;
// POST op=upload&path=P&mtime=T&crc=C[&replace=1] (body: the file), op=mkdir&path=P,
// op=delete&path=P (a folder with everything inside), op=rename&path=P&to=Q. Nothing inside /.loader
// is changed here.
static esp_err_t sdFiles(httpd_req_t * r) {
  std::string op = query(r, "op");
  bool post = r->method == HTTP_POST;
  if (!post && op == "list") {
    std::string dir = sdPath(query(r, "dir"), false);
    if (dir.empty()) return error(r, "400 Bad Request", "path");
    std::vector<SdEntry> entries;
    {
      std::lock_guard<std::recursive_mutex> g(card);
      cardCheck();
      if (!sdList(dir, entries)) return error(r, "404 Not Found", "missing");
    }
    std::string s = "[";
    for (size_t i = 0; i < entries.size(); ++i)
      s += std::string(i ? "," : "") + "{\"name\":" + jsonString(entries[i].name) +
           (entries[i].dir ? ",\"dir\":true" : "") + ",\"size\":" + decimal(entries[i].size) +
           ",\"time\":" + decimal(entries[i].time) + "}";
    return json(r, s + "]");
  }
  std::string rel = query(r, "path"), path = sdPath(rel, post);
  if (path.empty())
    return error(r, "400 Bad Request", post && strncasecmp(rel.c_str(), ".loader", 7) == 0 ? "readonly" : "path");
  if (!post && op == "get") {
    Piece piece;
    if (!piece.data) return error(r, "500 Internal Server Error", "memory");
    std::lock_guard<std::recursive_mutex> g(card);
    cardCheck();
    FILE * f = fopen(path.c_str(), "rb");
    if (!f) return error(r, "404 Not Found", "missing");
    std::string name = baseName(rel), disposition = "attachment; filename=\"";
    for (char c : name) disposition += c == '"' ? '_' : c;
    disposition += "\"";
    httpd_resp_set_type(r, "application/octet-stream");
    httpd_resp_set_hdr(r, "Content-Disposition", disposition.c_str());
    size_t n;
    while ((n = fread(piece.data, 1, CHUNK, f)) > 0)
      if (httpd_resp_send_chunk(r, piece.data, n) != ESP_OK) {
        fclose(f);
        return ESP_FAIL;
      }
    fclose(f);
    event(N_SENT, name);
    return httpd_resp_send_chunk(r, nullptr, 0);
  }
  if (!post) return error(r, "400 Bad Request", "path");
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  std::string name = baseName(rel);
  if (op == "upload") {
    if (exists(path) && query(r, "replace") != "1") return error(r, "409 Conflict", "exists");
    if (!sdMakeParents(path)) return error(r, "500 Internal Server Error", "write");
    std::string part = path + UPLOAD_SUFFIX;
    esp_err_t e = receive(r, part, name);
    if (e != ESP_OK) return e == ESP_FAIL ? ESP_FAIL : ESP_OK;
    working(N_COUNT, "", 0, 0);
    long mtime = atol(query(r, "mtime").c_str());
    if (mtime > 0) {
      struct utimbuf t = { mtime, mtime };
      utime(part.c_str(), &t);
    }
    remove(path.c_str());
    if (rename(part.c_str(), path.c_str()) != 0) return error(r, "500 Internal Server Error", "write");
    event(N_RECEIVED, name);
    LOG("web: card %s received", rel.c_str());
    return json(r, "{}");
  }
  if (op == "mkdir") {
    if (exists(path)) return error(r, "409 Conflict", "exists");
    if (!sdMakeParents(path) || mkdir(path.c_str(), 0777) != 0) return error(r, "500 Internal Server Error", "write");
    LOG("web: card folder %s made", rel.c_str());
    return json(r, "{}");
  }
  if (op == "delete") {
    if (!exists(path)) return error(r, "404 Not Found", "missing");
    bool ok = sdRemove(path);
    LOG("web: card %s deleted%s", rel.c_str(), ok ? "" : " in part");
    if (!ok) return error(r, "500 Internal Server Error", "write");
    event(N_DELETED, name);
    return json(r, "{}");
  }
  if (op == "rename") {
    std::string toRel = query(r, "to"), to = sdPath(toRel, true);
    if (to.empty())
      return error(r, "400 Bad Request", strncasecmp(toRel.c_str(), ".loader", 7) == 0 ? "readonly" : "path");
    if (!exists(path)) return error(r, "404 Not Found", "missing");
    if (exists(to)) return error(r, "409 Conflict", "exists");
    if (to.compare(0, path.size() + 1, path + "/") == 0) return error(r, "400 Bad Request", "path");  // into itself
    if (!sdMakeParents(to) || rename(path.c_str(), to.c_str()) != 0)
      return error(r, "500 Internal Server Error", "write");
    LOG("web: card %s renamed to %s", rel.c_str(), toRel.c_str());
    event(N_RENAMED, baseName(toRel));
    return json(r, "{}");
  }
  return error(r, "400 Bad Request", "path");
}

// A version of the card to flash: the menu does it at its next start (BOOT_REQUEST), then starts it
// (then=boot) or comes back to the WiFi mode (then=flash). Answers with its id and version, and the
// board restarts.
static esp_err_t bootRequest(httpd_req_t * r) {
  std::string rel = query(r, "path"), entry = query(r, "entry"), path = firmwarePath(rel, false);
  bool stay = query(r, "then") == "flash";
  if (path.empty()) return error(r, "400 Bad Request", "path");
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  std::vector<Emulator> catalog = scanCatalog(rel.substr(0, rel.find('/')));  // its emulator alone
  loadFingerprints(catalog);
  Version const * found = nullptr;
  for (auto const & e : catalog)
    for (auto const & v : e.versions)
      if (v.path == path && v.entry == entry) found = &v;
  if (!found) return error(r, "404 Not Found", "missing");
  FILE * f = fopen(BOOT_REQUEST, "wb");
  if (!f) return error(r, "500 Internal Server Error", "write");
  fprintf(f, "%s\t%s\n", found->id.c_str(), stay ? "flash" : "boot");
  if (fclose(f) != 0) return error(r, "500 Internal Server Error", "write");
  LOG("web: %s %s requested", stay ? "flashing" : "booting", found->id.c_str());
  json(r, "{\"id\":" + jsonString(found->id) + ",\"version\":" + jsonString(found->shown()) + "}");
  restartSoon();
  return ESP_OK;
}

// The fingerprint database, so the page can tell what a file is before sending it
static esp_err_t database(httpd_req_t * r) {
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-cache");  // it changes with the list of the card
  std::string s = "[";
  for (int i = 0; i < dbCount(); ++i) {
    DbEntry const & e = dbEntry(i);
    char sha[65];
    for (int k = 0; k < 32; ++k) snprintf(sha + 2 * k, 3, "%02x", e.sha[k]);
    s += std::string(i ? "," : "") + "[\"" + sha + "\"," + jsonString(e.emulator) + "," + jsonString(e.version) + "," +
         (e.official ? "1" : "0") + "," + decimal(e.origin) + "," + decimal(e.stage) + "," + decimal(e.needs) + "]";
    if (s.size() > 3000) {
      if (httpd_resp_send_chunk(r, s.data(), s.size()) != ESP_OK) return ESP_FAIL;
      s.clear();
    }
  }
  s += "]";
  if (httpd_resp_send_chunk(r, s.data(), s.size()) != ESP_OK) return ESP_FAIL;
  return httpd_resp_send_chunk(r, nullptr, 0);
}

// The list of known images in use (GET): its revision, whether it is the one of the card, its lines.
// POST: a firmware.db sent from the page, kept as the list of the card if it is good and newer;
// POST op=builtin: the list of the card goes, and the one built into the loader is used.
static esp_err_t knownImages(httpd_req_t * r) {
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  if (r->method == HTTP_POST && query(r, "op") == "builtin") {
    remove(DB_CARD);
    dbUseBuiltIn();
    LOG("web: the list of known images built in is used, the one of the card deleted");
  } else if (r->method == HTTP_POST) {
    if (r->content_len > 262144) return error(r, "413 Payload Too Large", "size");
    std::string part = std::string(DB_CARD) + ".tmp";
    if (receive(r, part, "firmware.db") != ESP_OK) return ESP_OK;  // receive() answered
    working(N_COUNT, "", 0, 0);
    DbFileInfo info;
    bool checked = dbCheckFile(part, info);
    bool newer = checked && info.revision > dbRevision();
    if (newer) {
      remove(DB_CARD);
      newer = rename(part.c_str(), DB_CARD) == 0 && dbUseFile(DB_CARD, info);
    } else
      remove(part.c_str());
    LOG("web: firmware.db, revision %u, %d lines: %s", (unsigned)info.revision, info.lines,
        !checked ? info.error.c_str()
        : newer  ? "used"
                 : "not newer than the one in use");
    if (!checked) return json(r, "{\"error\":" + jsonString(info.error) + "}", "422 Unprocessable Entity");
    if (!newer) return json(r, "{\"error\":\"older\"}", "409 Conflict");
  }
  return json(r, "{\"revision\":" + decimal(dbRevision()) + ",\"builtin\":" + decimal(dbBuiltInRevision()) +
                     ",\"card\":" + (dbFromCard() ? "true" : "false") + ",\"lines\":" + decimal(dbCount()) + "}");
}

// The last fault of the loader (faultlog.h): GET says it, or null; POST op=clear deletes it
static esp_err_t lastFault(httpd_req_t * r) {
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  if (r->method == HTTP_POST && query(r, "op") == "clear") {
    remove(FAULT_FILE);
    LOG("web: the last fault deleted");
  }
  FaultInfo f;
  if (!faultLoad(f)) return json(r, "{\"fault\":null}");
  return json(r, "{\"fault\":{\"version\":" + jsonString(f.version) + ",\"elf\":" + jsonString(f.elf) +
                     ",\"where\":" + jsonString(f.where) + ",\"reason\":" + decimal(f.reason) +
                     ",\"trace\":" + jsonString(f.trace) + ",\"count\":" + decimal(f.count) + "}}");
}

// Screenshots (Print Screen): the list, one of them, or deleting one
#define SHOTS LOADER_DIR "/screenshots"
static bool shotName(std::string const & n) {
  return !n.empty() && n.size() < 40 && n[0] != '.' && n.find('/') == std::string::npos &&
         n.find('\\') == std::string::npos;
}

static esp_err_t shots(httpd_req_t * r) {
  std::string name = query(r, "name");
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  if (name.empty()) {
    std::vector<std::string> names;
    if (DIR * d = opendir(SHOTS)) {
      while (dirent * e = readdir(d))
        if (e->d_name[0] != '.') names.push_back(e->d_name);
      closedir(d);
    }
    std::sort(names.begin(), names.end());
    std::string s = "[";
    for (size_t i = 0; i < names.size(); ++i) {
      struct stat st;
      stat((std::string(SHOTS "/") + names[i]).c_str(), &st);
      s += std::string(i ? "," : "") + "{\"name\":" + jsonString(names[i]) + ",\"size\":" + decimal(st.st_size) +
           ",\"time\":" + decimal(st.st_mtime) + "}";
    }
    return json(r, s + "]");
  }
  if (!shotName(name)) return error(r, "400 Bad Request", "path");
  std::string path = std::string(SHOTS "/") + name;
  if (r->method == HTTP_POST) {
    if (remove(path.c_str()) != 0) return error(r, "404 Not Found", "missing");
    return json(r, "{}");
  }
  Piece piece;
  if (!piece.data) return error(r, "500 Internal Server Error", "memory");
  FILE * f = fopen(path.c_str(), "rb");
  if (!f) return error(r, "404 Not Found", "missing");
  httpd_resp_set_type(r, "image/bmp");
  size_t n;
  while ((n = fread(piece.data, 1, CHUNK, f)) > 0)
    if (httpd_resp_send_chunk(r, piece.data, n) != ESP_OK) {
      fclose(f);
      return ESP_FAIL;
    }
  fclose(f);
  return httpd_resp_send_chunk(r, nullptr, 0);
}

// The settings of the emulators (nvsread.h). Without `from`: where they can be read, as
// [{"id":"flash","loaded":<id>}, {"id":<id>,"prev":<a previous copy too>}...]: the NVS partition in the
// flash (the settings of the version loaded) and the copy saved for each version. With
// from=flash|<id> (and prev=1 for the previous copy of a version): {"settings":[{"s","k","t","v"}...]}.
static std::vector<std::pair<std::string, bool>> savedSettings() {
  std::vector<std::pair<std::string, bool>> found;  // version id, has a previous copy
  DIR * emulators = opendir(SETTINGS_DIR);
  if (!emulators) return found;
  while (dirent * e = readdir(emulators)) {
    if (e->d_name[0] == '.' || e->d_type != DT_DIR) continue;
    std::string folder = std::string(SETTINGS_DIR "/") + e->d_name;
    DIR * versions = opendir(folder.c_str());
    if (!versions) continue;
    while (dirent * v = readdir(versions)) {
      struct stat st;
      std::string copy = folder + "/" + v->d_name + "/nvs.bin";
      if (v->d_name[0] == '.' || v->d_type != DT_DIR || stat(copy.c_str(), &st) != 0) continue;
      found.push_back({ std::string(e->d_name) + "/" + v->d_name, stat((copy + ".prev").c_str(), &st) == 0 });
    }
    closedir(versions);
  }
  closedir(emulators);
  std::sort(found.begin(), found.end());
  return found;
}

static esp_err_t nvsApi(httpd_req_t * r) {
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  std::string from = query(r, "from");
  std::vector<std::pair<std::string, bool>> saved = savedSettings();
  if (from.empty()) {
    std::string s = "[{\"id\":\"flash\",\"loaded\":" + jsonString(loadedId()) +
                    ",\"undo\":" + (nvsUndoAvailable() ? "true" : "false") + "}";
    for (auto const & v : saved)
      s += ",{\"id\":" + jsonString(v.first) + ",\"prev\":" + (v.second ? "true" : "false") + "}";
    return json(r, s + "]");
  }
  std::vector<NvsSetting> settings;
  bool read = false;
  if (from == "flash") {
    const esp_partition_t * p =
        esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_NVS, "nvs");
    if (!p) return error(r, "404 Not Found", "missing");
    read = nvsSettings([p](uint32_t o, uint8_t * d, uint32_t n) { return esp_partition_read(p, o, d, n) == ESP_OK; },
                       p->size, settings);
  } else {
    // only the copies listed above: the id never becomes a path by itself
    auto known = std::find_if(saved.begin(), saved.end(),
                              [&](std::pair<std::string, bool> const & v) { return v.first == from; });
    if (known == saved.end()) return error(r, "404 Not Found", "missing");
    std::string path =
        std::string(SETTINGS_DIR "/") + known->first + "/nvs.bin" + (query(r, "prev") == "1" ? ".prev" : "");
    FILE * f = fopen(path.c_str(), "rb");
    struct stat st;
    if (!f || stat(path.c_str(), &st) != 0) {
      if (f) fclose(f);
      return error(r, "404 Not Found", "missing");
    }
    read = nvsSettings(
        [f](uint32_t o, uint8_t * d, uint32_t n) { return fseek(f, o, SEEK_SET) == 0 && fread(d, 1, n, f) == n; },
        st.st_size, settings);
    fclose(f);
  }
  if (!read) return error(r, "500 Internal Server Error", "read");
  // a saved copy with the changes still pending from the editor, marked
  std::vector<bool> pending(settings.size(), false);
  if (from != "flash" && query(r, "prev") != "1") nvsEditsOverlay(settings, nvsEditsRead(nvsEditsPath(from)), pending);
  // a piece at a time: the whole answer in one text did not always fit without PSRAM
  httpd_resp_set_type(r, "application/json");
  httpd_resp_set_hdr(r, "Cache-Control", "no-store");
  bool ok = true;
  auto send = [&](std::string const & s) { ok = ok && httpd_resp_send_chunk(r, s.data(), s.size()) == ESP_OK; };
  send("{\"undo\":" + std::string(from == "flash" && nvsUndoAvailable() ? "true" : "false") + ",\"settings\":[");
  for (size_t i = 0; i < settings.size() && ok; ++i) {
    NvsSetting const & n = settings[i];
    send(std::string(i ? "," : "") + "{\"s\":" + jsonString(n.space) + ",\"k\":" + jsonString(n.key) + ",\"t\":\"" +
         n.type + "\",\"v\":" + jsonString(n.value) + (pending[i] ? ",\"p\":1" : "") + "}");
  }
  send("]}");
  if (!ok) return ESP_FAIL;
  return httpd_resp_send_chunk(r, nullptr, 0);
}

// The figures of the diagnosis panel (stats.h): memory, load of the cores, stacks
static esp_err_t statsApi(httpd_req_t * r) {
  if (query(r, "log") == "1") logMemory("asked from the page");  // with the stack left of every task
  return json(r, sysStatsJson(sysStats()));
}

// NVS editor. op=save writes the changes in the body (nvsedit.h, one per line): from=flash into the
// settings of the emulator loaded, now (op=undo puts back the partition as it was before the last
// save); from=<a saved copy> as pending until that version is loaded (op=forget drops one, s and k,
// or all of them)
static esp_err_t nvsEditApi(httpd_req_t * r) {
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  std::string from = query(r, "from"), op = query(r, "op");
  bool flash = from == "flash";
  if (!flash) {
    std::vector<std::pair<std::string, bool>> saved = savedSettings();
    if (std::none_of(saved.begin(), saved.end(),
                     [&](std::pair<std::string, bool> const & v) { return v.first == from; }))
      return error(r, "404 Not Found", "missing");
  }
  if (op == "undo" && flash) return nvsUndo() ? json(r, "{}") : error(r, "409 Conflict", "nvsundo");
  if (op == "forget" && !flash)
    return nvsEditsForget(nvsEditsPath(from), query(r, "s"), query(r, "k"))
               ? json(r, "{}")
               : error(r, "500 Internal Server Error", "write");
  if (op != "save") return error(r, "400 Bad Request", "op");
  if (r->content_len == 0 || r->content_len > 16384) return error(r, "400 Bad Request", "nvsline");
  std::string body(r->content_len, 0);
  for (size_t got = 0, timeouts = 0; got < body.size();) {
    int n = httpd_req_recv(r, &body[got], body.size() - got);
    if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 5) continue;
    if (n <= 0) return ESP_FAIL;
    got += n;
  }
  std::vector<NvsEdit> edits;
  std::string bad;
  if (!nvsEditsParse(body, edits, bad)) return error(r, "400 Bad Request", ("nvs" + bad).c_str());
  bool ok = flash ? nvsWriteEdits(edits) == ESP_OK : nvsEditsAdd(nvsEditsPath(from), edits);
  return ok ? json(r, "{}") : error(r, "500 Internal Server Error", "write");
}

// The logo of an emulator (logos.h). GET: the one on the card, or the one built in (header X-Logo:
// card or built-in). POST: the body is a new one for the card; with op=delete, the one on the card is
// deleted and the one built in, if any, is used again. The menu shows it the next time it starts.
static esp_err_t logo(httpd_req_t * r) {
  std::string key = query(r, "emu"), path = logoPath(key);
  struct stat st;
  if (path.empty() || (!findEmulator(key) && stat((std::string(FIRMWARES_DIR "/") + key).c_str(), &st) != 0))
    return error(r, "400 Bad Request", "path");
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  if (r->method == HTTP_GET) {
    std::string data = readLogo(key);
    const char * source = "card";
    if (data.empty()) {
      Image img = loadImage(key);
      if (!img.data) return error(r, "404 Not Found", "missing");
      data.assign((const char *)img.data, img.size);
      source = "built-in";
    }
    httpd_resp_set_type(r, "application/octet-stream");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    httpd_resp_set_hdr(r, "X-Logo", source);
    return httpd_resp_send(r, data.data(), data.size());
  }
  if (query(r, "op") == "delete") {
    if (remove(path.c_str()) != 0) return error(r, "404 Not Found", "missing");
    LOG("web: logo of %s deleted", key.c_str());
    return json(r, "{}");
  }
  if (r->content_len < 10 || r->content_len > LOGO_MAX_SIZE) return error(r, "400 Bad Request", "logo");
  std::string data(r->content_len, 0);
  for (size_t got = 0, timeouts = 0; got < data.size();) {
    int n = httpd_req_recv(r, &data[got], data.size() - got);
    if (n == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 5) continue;
    if (n <= 0) return ESP_FAIL;
    got += n;
  }
  int w, h;
  if (!checkLogo((const uint8_t *)data.data(), data.size(), w, h)) return error(r, "400 Bad Request", "logo");
  mkdir(LOGOS_DIR, 0777);
  std::string tmp = path + ".tmp";
  FILE * f = fopen(tmp.c_str(), "wb");
  bool ok = f && fwrite(data.data(), 1, data.size(), f) == data.size();
  if (f) ok = fclose(f) == 0 && ok;
  remove(path.c_str());
  if (!ok || rename(tmp.c_str(), path.c_str()) != 0 || readLogo(key) != data) {
    remove(tmp.c_str());
    return error(r, "500 Internal Server Error", "write");
  }
  LOG("web: logo of %s saved, %dx%d", key.c_str(), w, h);
  return json(r, "{}");
}

// The settings of loader.ini that make sense from the page (not the network: it is in use)
static std::string settingsJson(Config const & c) {
  return std::string("{\"language\":\"") + LANG_CODE[c.lang] + "\",\"theme\":\"" + THEME_KEYS[c.theme] +
         "\",\"menu\":\"" + MENU_KEYS[c.menu] + "\",\"autoboot\":" + decimal(c.autoboot) +
         ",\"screensaver\":" + decimal(c.screensaver) + ",\"verify\":" + (c.verify ? "1" : "0") +
         ",\"video_sync\":" + (c.videoSync ? "1" : "0") + ",\"joystick_sync\":" + (c.joystickSync ? "1" : "0") +
         ",\"reset_button_off\":" + (c.resetButtonOff ? "1" : "0") + ",\"easter_eggs\":" + (c.easterEggs ? "1" : "0") +
         ",\"board_sync\":" + (c.boardSync ? "1" : "0") + ",\"start_msg_off\":" + (c.startMsgOff ? "1" : "0") +
         ",\"loader_offer\":" + (c.loaderOffer ? "1" : "0") + ",\"csync\":" + (c.compositeSync ? "1" : "0") +
         ",\"bluetooth\":" + (c.bluetooth ? "1" : "0") + ",\"bluetooth_share\":" + (c.bluetoothShare ? "1" : "0") +
         ",\"log\":" + (c.log ? "1" : "0") + ",\"prereleases\":" + (c.updatePrereleases ? "1" : "0") +
         ",\"update_check\":" + (c.updateCheck ? "1" : "0") + ",\"db_update\":" + (c.dbUpdate ? "1" : "0") +
         ",\"scan_seconds\":" + decimal(c.scanSeconds) + "}";
}

static esp_err_t settingsApi(httpd_req_t * r) {
  if (!settings) return error(r, "500 Internal Server Error", "memory");
  std::lock_guard<std::recursive_mutex> g(card);
  cardCheck();
  if (r->method == HTTP_POST) {
    Config & c = *settings;
    auto number = [&](const char * key, int & to, int low, int high) {
      std::string v = query(r, key);
      if (!v.empty()) to = std::max(low, std::min(high, atoi(v.c_str())));
    };
    auto flag = [&](const char * key, bool & to) {
      std::string v = query(r, key);
      if (!v.empty()) to = v == "1";
    };
    std::string lang = query(r, "language");
    for (int l = 0; l < LANG_COUNT; ++l)
      if (lang == LANG_CODE[l]) {
        c.lang = (Lang)l;
        language = (Lang)l;
      }
    int t = themeIndex(query(r, "theme"));
    if (t >= 0) c.theme = t;
    int m = menuIndex(query(r, "menu"));
    if (m >= 0) c.menu = m;
    number("autoboot", c.autoboot, 0, 30);
    number("screensaver", c.screensaver, 0, 60);
    number("scan_seconds", c.scanSeconds, 2, 10);
    flag("verify", c.verify);
    flag("video_sync", c.videoSync);
    flag("joystick_sync", c.joystickSync);
    flag("reset_button_off", c.resetButtonOff);
    flag("easter_eggs", c.easterEggs);
    flag("board_sync", c.boardSync);
    flag("start_msg_off", c.startMsgOff);
    if (!c.boardSync) c.startMsgOff = false;  // only with the board told (config.h)
    flag("loader_offer", c.loaderOffer);
    flag("update_check", c.updateCheck);
    flag("db_update", c.dbUpdate);
    flag("csync", c.compositeSync);
    flag("bluetooth", c.bluetooth);
    flag("bluetooth_share", c.bluetoothShare);
    flag("log", c.log);
    flag("prereleases", c.updatePrereleases);
    if (!c.save()) return error(r, "500 Internal Server Error", "write");
    logToCard(c.log);
    LOG("web: settings saved");
  }
  return json(r, settingsJson(*settings));
}

bool webStart(Lang lang, int kHz) {
  language = lang;
  cardKHz = kHz;
  logCardLock(cardLock, cardUnlock);
  httpd_config_t c = HTTPD_DEFAULT_CONFIG();
  c.stack_size = 6144;
  c.core_id = 0;            // with WiFi: core 1 generates the picture (see github.cpp)
  c.max_uri_handlers = 34;  // the routes of uris[] below, and room for two more
  c.lru_purge_enable = true;
  c.recv_wait_timeout = 10;
  c.send_wait_timeout = 10;
  if (httpd_start(&server, &c) != ESP_OK) return false;
  const httpd_uri_t uris[] = {
    { "/", HTTP_GET, page, nullptr },
    { "/api/info", HTTP_GET, info, nullptr },
    { "/api/list", HTTP_GET, list, nullptr },
    { "/api/upload", HTTP_POST, upload, nullptr },
    { "/api/delete", HTTP_POST, erase, nullptr },
    { "/api/rename", HTTP_POST, move, nullptr },
    { "/api/download", HTTP_GET, download, nullptr },
    { "/api/system", HTTP_POST, updateApp, nullptr },
    { "/api/log", HTTP_GET, sendLog, nullptr },
    { "/api/github/test", HTTP_GET, githubTest, nullptr },
    { "/api/github/scan", HTTP_GET, versionsScan, nullptr },
    { "/api/github/get", HTTP_POST, versionsGet, nullptr },
    { "/api/db", HTTP_GET, database, nullptr },
    { "/api/known", HTTP_GET, knownImages, nullptr },
    { "/api/known", HTTP_POST, knownImages, nullptr },
    { "/api/fault", HTTP_GET, lastFault, nullptr },
    { "/api/fault", HTTP_POST, lastFault, nullptr },
    { "/api/boot", HTTP_POST, bootRequest, nullptr },
    { "/api/sd", HTTP_GET, sdFiles, nullptr },
    { "/api/sd", HTTP_POST, sdFiles, nullptr },
    { "/api/log", HTTP_POST, clearLog, nullptr },
    { "/api/shots", HTTP_GET, shots, nullptr },
    { "/api/shots", HTTP_POST, shots, nullptr },
    { "/api/settings", HTTP_GET, settingsApi, nullptr },
    { "/api/settings", HTTP_POST, settingsApi, nullptr },
    { "/api/logo", HTTP_GET, logo, nullptr },
    { "/api/logo", HTTP_POST, logo, nullptr },
    { "/api/nvs", HTTP_GET, nvsApi, nullptr },
    { "/api/nvs", HTTP_POST, nvsEditApi, nullptr },
    { "/api/stats", HTTP_GET, statsApi, nullptr },
  };
  for (auto const & u : uris) httpd_register_uri_handler(server, &u);
  return true;
}

void webStop() {
  if (server) httpd_stop(server);
  server = nullptr;
}
