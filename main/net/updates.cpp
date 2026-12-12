#include "updates.h"

#include <algorithm>
#include <ctype.h>
#include <iterator>
#include <mutex>
#include <stdio.h>

#include "esp_heap_caps.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "binfile.h"
#include "catalog.h"
#include "emulators.h"
#include "files.h"
#include "fingerprint.h"
#include "github.h"
#include "logger.h"
#include "manifest.h"
#include "sha256.h"
#include "stats.h"
#include "text.h"
#include "update.h"
#include "web.h"

static std::mutex lock;
static UpdateSettings settings;
static ScanResult result;
static volatile ScanState state = SCAN_NONE;
static std::vector<ScanStep> steps;
static HttpsStats * live = nullptr;  // of the request running, for its bytes

std::vector<ScanStep> updatesSteps() {
  std::lock_guard<std::mutex> g(lock);
  std::vector<ScanStep> s = steps;
  for (auto & x : s)
    if (x.state == STEP_WORKING && live) x.bytes = live->bytes;
  return s;
}

static void setStep(size_t i, StepState st, int offers = 0, int fresh = 0) {
  std::lock_guard<std::mutex> g(lock);
  if (i >= steps.size()) return;
  steps[i].state = st;
  steps[i].offers = offers;
  steps[i].fresh = fresh;
  if (live) steps[i].bytes = live->bytes;
}

void updatesConfigure(UpdateSettings const & s) { settings = s; }

ScanState updatesState() { return state; }

void updatesSummary(uint32_t & serial, int & fresh) {
  std::lock_guard<std::mutex> g(lock);
  serial = result.serial;
  fresh = result.fresh;
}

ScanResult updatesResult() {
  std::lock_guard<std::mutex> g(lock);
  return result;
}

void updatesVisit(std::function<void(ScanResult const &)> const & f) {
  std::lock_guard<std::mutex> g(lock);
  f(result);
}

bool updatesOffer(size_t index, Offer & out) {
  std::lock_guard<std::mutex> g(lock);
  if (index >= result.offers.size()) return false;
  out = result.offers[index];
  return true;
}

bool updatesPartial() {
  std::lock_guard<std::mutex> g(lock);
  return result.partial;
}

// What the board has: versions running and emulator files on the card (zip entries too)
static Installed installed() {
  Installed h;
  h.loader = esp_ota_get_app_description()->version;
  cardLock();
  for (int e = 0; e < (int)emulators().size(); ++e) {
    std::set<std::string> & names = h.files[1 + e];
    for (auto const & f : listFirmwares(emulators()[e].key)) {
      std::string name = f.path.substr(f.path.rfind('/') + 1);
      names.insert(toLower(name));
      std::vector<ZipEntry> entries;
      if (endsWithNoCase(name, ".zip") && zipEntries(FIRMWARES_DIR "/" + f.path, entries))
        for (auto const & z : entries) names.insert(toLower(z.name.substr(z.name.rfind('/') + 1)));
    }
  }
  cardUnlock();
  return h;
}

// The manifest of a web installer (manifest.h), read whole: it is small
static bool readManifest(std::string const & url, WebManifest & m, HttpsStats & stats, std::string & err) {
  static const size_t MAX_MANIFEST = 8192;
  std::string text;
  bool got = httpsGet(
      url, "application/json",
      [&](const uint8_t * d, size_t n) {
        text.append((const char *)d, n);
        return text.size() <= MAX_MANIFEST;
      },
      stats, err);
  if (!got) return false;
  if (!parseManifest(text, m)) {
    err = "not a manifest of a web installer";
    return false;
  }
  return true;
}

static bool loaderOnlyScan = false;

// The list of known images (fingerprint.h): firmware.json says its revision; when newer than the one in
// use, firmware.db is downloaded next to the list of the card, checked (size, SHA-256, every line) and
// used from now on, before the offers are given what suits this board
static void updateList(size_t step, ScanResult & r) {
  setStep(step, STEP_WORKING);
  HttpsStats stats;
  {
    std::lock_guard<std::mutex> g(lock);
    live = &stats;
  }
  std::string err, json, why;
  int before = dbCount();
  bool ok = httpsGet(
      settings.listUrl + "firmware.json", "application/json",
      [&](const uint8_t * d, size_t n) {
        if (json.size() + n > 1024) return false;
        json.append((const char *)d, n);
        return true;
      },
      stats, err);
  DbRemote remote;
  if (ok && !dbRemoteInfo(json, remote)) {
    ok = false;
    err = "firmware.json not understood";
  }
  if (ok && remote.format != DB_FORMAT)
    why = "format " + std::to_string(remote.format) + ", this loader reads " + std::to_string(DB_FORMAT);
  else if (ok && remote.revision <= dbRevision())
    why = "revision " + std::to_string(remote.revision) + ", the one in use";
  else if (ok) {
    std::string part = std::string(DB_CARD) + ".tmp";
    Sha256 sha;
    uint32_t size = 0;
    cardLock();
    FILE * f = fopen(part.c_str(), "wb");
    cardUnlock();
    ok = f && httpsGet(
                  settings.listUrl + "firmware.db", "application/octet-stream",
                  [&](const uint8_t * d, size_t n) {
                    sha.update(d, n);
                    size += n;
                    cardLock();
                    bool written = size <= 262144 && fwrite(d, 1, n, f) == n;
                    cardUnlock();
                    return written;
                  },
                  stats, err);
    cardLock();
    if (f) ok = fclose(f) == 0 && ok;
    uint8_t digest[32];
    sha.final(digest);
    char hex[65];
    for (int i = 0; i < 32; ++i) snprintf(hex + i * 2, 3, "%02x", digest[i]);
    DbFileInfo info;
    if (ok && (size != remote.size || remote.sha256 != hex)) {
      ok = false;
      err = "firmware.db is not the one firmware.json describes";
    } else if (ok && !dbCheckFile(part, info)) {
      ok = false;
      err = "firmware.db: " + info.error;
    } else if (ok && info.revision != remote.revision) {
      ok = false;
      err = "firmware.db has another revision";
    }
    if (ok) {
      remove(DB_CARD);
      ok = rename(part.c_str(), DB_CARD) == 0 && dbUseFile(DB_CARD, info);
      if (!ok) err = "firmware.db not used: " + info.error;
    } else
      remove(part.c_str());
    cardUnlock();
  }
  {
    std::lock_guard<std::mutex> g(lock);
    live = nullptr;
  }
  if (!ok) {
    setStep(step, STEP_FAILED);
    r.errors.push_back("firmware.db: " + err);
    LOG("known images: %s failed, %s", settings.listUrl.c_str(), err.c_str());
    return;
  }
  int added = dbCount() - before;
  setStep(step, STEP_DONE, dbCount(), added > 0 ? added : 0);
  if (why.empty())
    LOG("known images: list revision %u used, %d lines (%d before)", (unsigned)dbRevision(), dbCount(), before);
  else
    LOG("known images: nothing to get (%s)", why.c_str());
}

// Releases read from each repository: fewer without PSRAM, where every offer kept in memory is taken
// from what TLS needs for the next connection
static int releasesWanted = 10;

static void scan() {
  releasesWanted = hostBoard.psramKB == 0 ? 4 : 10;
  bool withList = !loaderOnlyScan && settings.dbUpdate && !settings.listUrl.empty();
  ScanResult r;
  r.partial = loaderOnlyScan;
  // a GitHub repository (owner/repo) or the manifest of a web installer (https://...)
  struct Source {
    std::string repo;
    Target kind;
    bool web;
  };
  std::vector<Source> sources = { { settings.loaderRepo, TARGET_LOADER, false } };
  for (int e = 0; e < (int)emulators().size() && !loaderOnlyScan; ++e) {
    if (e < (int)settings.emulatorRepo.size()) sources.push_back({ settings.emulatorRepo[e], 1 + e, false });
    if (e < (int)settings.emulatorWeb.size()) sources.push_back({ settings.emulatorWeb[e], 1 + e, true });
  }
  {
    // the last result goes now: its memory is for TLS (a search running offers nothing)
    std::lock_guard<std::mutex> g(lock);
    uint32_t serial = result.serial;
    result = ScanResult();
    result.serial = serial;
    steps.clear();
    ScanStep clock;
    clock.kind = TARGET_CLOCK;
    clock.repo = "pool.ntp.org";
    steps.push_back(clock);
    if (withList) {
      ScanStep list;
      list.kind = TARGET_LIST;
      list.repo = settings.listUrl + "firmware.db";
      steps.push_back(list);
    }
    for (auto const & s : sources)
      if (!s.repo.empty()) {
        ScanStep x;
        x.kind = s.kind;
        x.repo = s.repo;
        steps.push_back(x);
      }
  }
  setStep(0, STEP_WORKING);
  Installed have = installed();
  if (!githubClock(15000)) {
    r.errors.push_back("clock: no answer from pool.ntp.org");
    setStep(0, STEP_FAILED);
  } else {
    setStep(0, STEP_DONE);
    size_t step = 0;
    if (withList) updateList(++step, r);
    for (auto const & s : sources) {
      if (s.repo.empty()) continue;
      ++step;
      std::vector<Release> releases;
      HttpsStats stats;
      std::string err;
      {
        std::lock_guard<std::mutex> g(lock);
        live = &stats;
      }
      setStep(step, STEP_WORKING);
      // fewer releases of the extra emulators: the offers of every repository stay in memory
      bool extra = s.kind > 0 && s.kind <= (int)emulators().size() && emulators()[s.kind - 1].extra;
      WebManifest manifest;
      auto read = [&]() {
        return s.web ? readManifest(s.repo, manifest, stats, err)
                     : githubReleases(s.repo, extra ? EXTRA_RELEASES : releasesWanted, releases, stats, err);
      };
      bool ok = read();
      // a connection that did not open (connect 0x7002) is tried once more: without PSRAM, a moment
      // without memory for TLS made one source of six fail now and then
      if (!ok && err.compare(0, 7, "connect") == 0) {
        LOG("versions: %s, %s, trying again", s.repo.c_str(), err.c_str());
        vTaskDelay(pdMS_TO_TICKS(1000));
        err.clear();
        releases.clear();
        manifest = WebManifest();
        ok = read();
      }
      if (!ok) {
        setStep(step, STEP_FAILED);
        {
          std::lock_guard<std::mutex> g(lock);
          live = nullptr;
        }
        r.errors.push_back(s.repo + ": " + err);
        LOG("versions: %s failed, %s, internal %u, block %u", s.repo.c_str(), err.c_str(),
            (unsigned)stats.lowestInternal, (unsigned)stats.lowestBlock);
        continue;
      }
      // prereleases too with update_channel=prerelease, or when the board runs one already (a beta)
      bool pre = settings.prereleases || have.loader.find('-') != std::string::npos;
      std::vector<Offer> o =
          s.web ? offersOfManifest(s.repo, s.kind, manifest, have) : offersOf(s.repo, s.kind, releases, pre, have);
      int fresh = 0;
      for (auto const & x : o)
        if (x.state == OFFER_NEW) ++fresh;
      setStep(step, STEP_DONE, o.size(), fresh);
      {
        std::lock_guard<std::mutex> g(lock);
        live = nullptr;
      }
      if (s.web)
        LOG("versions: %s, %s %s, internal %u, block %u", s.repo.c_str(), manifest.name.c_str(),
            manifest.version.c_str(), (unsigned)stats.lowestInternal, (unsigned)stats.lowestBlock);
      else
        LOG("versions: %s, %d releases, %d files, lowest free %u, internal %u, block %u", s.repo.c_str(),
            (int)releases.size(), (int)o.size(), (unsigned)stats.lowestFree, (unsigned)stats.lowestInternal,
            (unsigned)stats.lowestBlock);
      r.offers.insert(r.offers.end(), std::make_move_iterator(o.begin()), std::make_move_iterator(o.end()));
    }
  }
  // what the database says of each version for this board; nothing of the loader nor of the extra
  // emulators, which it does not know
  for (auto & o : r.offers) {
    int e = o.target - 1;
    if (o.target == TARGET_LOADER || e < 0 || e >= (int)emulators().size() || emulators()[e].extra) continue;
    o.fit = versionFit(targetKey(o.target), o.version, hostBoard);
    // a version on the card: what its image is, when the name of the release is not that of the database
    if (o.fit == FIT_UNKNOWN && o.state == OFFER_ON_CARD)
      o.fit =
          fileFit(targetKey(o.target), std::string(FIRMWARES_DIR "/") + targetKey(o.target) + "/" + o.file, hostBoard);
  }
  // loader and WiFi mode first, then the emulators, as in TARGET order; newest first in each
  std::stable_sort(r.offers.begin(), r.offers.end(),
                   [](Offer const & a, Offer const & b) { return a.target < b.target; });
  for (auto const & o : r.offers)
    if (o.state == OFFER_NEW) ++r.fresh;
  std::lock_guard<std::mutex> g(lock);
  r.serial = result.serial + 1;
  result = std::move(r);  // not a copy: without PSRAM a second list did not always fit
}

static void scanTask(void *) {
  scan();
  logMemory("versions looked for");
  state = SCAN_DONE;
  vTaskDelete(nullptr);
}

std::vector<size_t> updatesFirstInstall() {
  std::lock_guard<std::mutex> g(lock);
  std::vector<size_t> out;
  for (int e = 0; e < (int)emulators().size(); ++e) {
    if (emulators()[e].extra) continue;
    Target t = 1 + e;
    int web = -1, stable = -1, any = -1;
    for (size_t i = 0; i < result.offers.size(); ++i) {
      Offer const & o = result.offers[i];
      if (o.target != t || o.fit != FIT_OK) continue;  // only what is known to suit the board
      if (any < 0) any = i;                            // newest first in each target
      if (!o.url.empty() && web < 0) web = i;
      if (!o.prerelease && stable < 0) stable = i;
    }
    int pick = web >= 0 ? web : stable >= 0 ? stable : any;
    if (pick >= 0) out.push_back(pick);
  }
  return out;
}

void updatesScan(bool loaderOnly) {
  if (state == SCAN_RUNNING) return;
  loaderOnlyScan = loaderOnly;
  state = SCAN_RUNNING;
  // its own stack is the one of TLS (core 0, with WiFi: see runWithTlsStack)
  if (xTaskCreatePinnedToCore(scanTask, "versions", TLS_STACK, nullptr, 5, nullptr, 0) != pdPASS) state = SCAN_DONE;
}

GetResult updatesGet(size_t index, std::function<void(uint32_t, uint32_t)> const & progress, std::string & error,
                     std::function<void(NStr)> const & stage) {
  Offer o;
  {
    std::lock_guard<std::mutex> g(lock);
    if (index >= result.offers.size()) {
      error = "no such offer";
      return GET_FAILED;
    }
    o = result.offers[index];
  }
  bool emulator = o.target != TARGET_LOADER;
  std::string dest = emulator ? std::string(FIRMWARES_DIR "/") + targetKey(o.target) + "/" + o.file : "";
  std::string part = emulator ? dest + UPLOAD_SUFFIX : std::string(LOADER_DIR "/update" UPLOAD_SUFFIX);
  if (emulator && firmwarePath(targetKey(o.target) + "/" + o.file, true).empty()) {
    error = "file name not allowed";
    return GET_FAILED;
  }
  GetResult res = GET_FAILED;
  LOG("versions: getting %s, %u bytes free, largest block %u", o.asset.c_str(), (unsigned)esp_get_free_heap_size(),
      (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));
  runWithTlsStack([&]() {
    cardLock();
    if (emulator) makeParents(dest);
    FILE * f = fopen(part.c_str(), "wb");
    cardUnlock();
    if (!f) {
      error = "write";
      return;
    }
    Sha256 sha;
    bool written = true;
    HttpsStats stats;
    bool got = httpsGet(
        offerUrl(o), "application/octet-stream",
        [&](const uint8_t * d, size_t n) {
          sha.update(d, n);
          cardLock();
          written = fwrite(d, 1, n, f) == n && written;
          cardUnlock();
          progress(stats.bytes, o.size ? o.size : stats.length);
          return written;
        },
        stats, error);
    cardLock();
    written = fclose(f) == 0 && written;
    cardUnlock();
    uint8_t digest[32];
    sha.final(digest);
    char hex[65];
    for (int i = 0; i < 32; ++i) snprintf(hex + i * 2, 3, "%02x", digest[i]);
    LOG("versions: %s %s, %u bytes in %d ms, sha256 %s, lowest free %u, lowest block %u", o.asset.c_str(),
        got ? "downloaded" : error.c_str(), (unsigned)stats.bytes, stats.ms,
        o.sha256.empty()  ? "not given"
        : o.sha256 == hex ? "ok"
                          : "WRONG",
        (unsigned)stats.lowestFree, (unsigned)stats.lowestBlock);
    cardLock();
    if (!got || !written) {
      if (error.empty()) error = "write";
      remove(part.c_str());
    } else if (!o.sha256.empty() && o.sha256 != hex) {
      error = "sha256";
      remove(part.c_str());
    } else if (emulator) {
      if (stage) stage(N_CHECKING);
      Content c = checkContent(part, o.file);
      if (c != CONTENT_OK) {
        error = "content";
        remove(part.c_str());
      } else {
        remove(dest.c_str());
        if (rename(part.c_str(), dest.c_str()) == 0)
          res = GET_SAVED;
        else
          error = "write";
      }
    } else {
      AppInfo app;
      if (stage) stage(N_UPDATING);
      SystemResult s = installSystem(part, app);
      if (s == SYSTEM_SAVED)
        res = GET_UPDATE_SAVED;
      else
        error = s == SYSTEM_REJECTED ? "content" : "write";
    }
    cardUnlock();
  });
  if (res == GET_SAVED) {
    // its fingerprint now, so the page and the menu know what it is
    if (stage) stage(N_CHECKING);
    cardLock();
    fingerprintFile(targetKey(o.target).c_str(), dest);
    cardUnlock();
  }
  if (res != GET_FAILED) {
    // the offer is now on the card or installed
    std::lock_guard<std::mutex> g(lock);
    if (index < result.offers.size() && result.offers[index].state == OFFER_NEW) {
      result.offers[index].state = emulator ? OFFER_ON_CARD : OFFER_INSTALLED;
      --result.fresh;
    }
  }
  return res;
}
