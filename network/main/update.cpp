#include "update.h"
#include <stdio.h>
#include "esp_ota_ops.h"
#include "esp_image_format.h"
#include "catalog.h"
#include "files.h"
#include "flashsync.h"
#include "logger.h"

static const esp_partition_t * loaderPart() {
  return esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
}

static bool valid(const esp_partition_t * p) {
  esp_partition_pos_t pos = { p->address, p->size };
  esp_image_metadata_t meta;
  return esp_image_verify(ESP_IMAGE_VERIFY_SILENT, &pos, &meta) == ESP_OK;
}

std::string loaderVersion() {
  const esp_partition_t * p = loaderPart();
  esp_app_desc_t d;
  if (!p || esp_ota_get_partition_description(p, &d) != ESP_OK || !valid(p)) return "";
  return d.version;
}

bool installLoader(uint32_t length, Progress const & progress) {
  const esp_partition_t * p = loaderPart();
  if (!p || length > p->size) return false;
  FILE * f = fopen(LOADER_BIN, "rb");
  if (!f) return false;
  FlashIo io = {
    p->size,
    [p](uint32_t o, void * d, uint32_t n) { return esp_partition_read(p, o, d, n) == ESP_OK; },
    [p](uint32_t o, uint32_t n) { return esp_partition_erase_range(p, o, n) == ESP_OK; },
    [p](uint32_t o, const void * d, uint32_t n) { return esp_partition_write(p, o, d, n) == ESP_OK; },
  };
  Reader source = [f](uint32_t o, uint8_t * d, uint32_t n) { return fseek(f, o, SEEK_SET) == 0 && fread(d, 1, n, f) == n; };
  SyncStats stats;
  SyncResult r = flashSync(io, length, source, progress, stats);
  fclose(f);
  bool ok = r == SYNC_OK && valid(p);
  LOG("loader update: %s, %u sectors written, %u the same", ok ? "verified" : "FAILED", (unsigned) stats.written,
      (unsigned) stats.same);
  return ok;
}

bool repairLoader(Progress const & progress) {
  if (!loaderVersion().empty()) return false;
  AppInfo info;
  if (!checkApp(LOADER_BIN, info) || info.project != LOADER_PROJECT) {
    LOG("the loader partition is not valid and there is no good %s", LOADER_BIN);
    return false;
  }
  LOG("repairing the loader with %s %s", LOADER_BIN, info.version.c_str());
  return installLoader(info.length, progress);
}

SystemResult installSystem(std::string const & part, AppInfo & app, Progress const & progress) {
  bool ok = checkApp(part, app), loader = ok && app.project == LOADER_PROJECT;
  const esp_partition_t * p = esp_partition_find_first(ESP_PARTITION_TYPE_APP,
      loader ? ESP_PARTITION_SUBTYPE_APP_FACTORY : ESP_PARTITION_SUBTYPE_APP_OTA_1, nullptr);
  if (!ok || (!loader && app.project != NETWORK_PROJECT) || !p || app.length > p->size) {
    remove(part.c_str());
    LOG("update rejected, %s", ok ? app.project.c_str() : "not a complete app image");
    return SYSTEM_REJECTED;
  }
  const char * target = loader ? LOADER_BIN : NETWORK_BIN;
  remove(target);
  if (rename(part.c_str(), target) != 0) return SYSTEM_FAILED;
  if (!loader) {
    // this app cannot overwrite itself: the loader installs it and starts it again
    FILE * f = fopen(NETWORK_START, "wb");
    if (f) fclose(f);
    LOG("network app %s received, restarting to install it", app.version.c_str());
    return SYSTEM_NETWORK_SAVED;
  }
  LOG("loader %s received, installing", app.version.c_str());
  return installLoader(app.length, progress) ? SYSTEM_LOADER_INSTALLED : SYSTEM_FAILED;
}
