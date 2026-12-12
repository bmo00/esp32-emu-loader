#include "github.h"

#include <atomic>
#include <string.h>
#include <time.h>

#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_sntp.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "mbedtls/platform.h"

#include "logger.h"

#define USER_AGENT "emu-loader-esp32"

// Memory of mbedTLS (CONFIG_MBEDTLS_CUSTOM_MEM_ALLOC, set by githubReserve): PSRAM first, internal RAM only without it. In the
// WiFi mode the internal RAM left (video, WiFi, the web server) is fragmented after a few connections,
// and a TLS handshake that cannot get its buffers fails to connect.
//
// Without PSRAM the input buffer of TLS (16.7 KB in one piece) is kept from the start of the WiFi mode
// (githubReserve): after the first connections there were 60 KB free and no block that long, and a
// connection failed now and then. One connection at a time uses it; another one gets its own.
static void * inputBuffer = nullptr;
static std::atomic<bool> inputBufferUsed(false);
// For the log: what mbedTLS asked for and did not get since the connection started
static std::atomic<uint32_t> tlsFailures(0), tlsFailedBytes(0);
// what mbedTLS asks for: the 16384 bytes of a record and its header, MAC and padding
static constexpr size_t INPUT_LEAST = 16384, INPUT_MOST = 17 * 1024;

static void * tlsCalloc(size_t n, size_t size) {
  size_t bytes = n * size;
  if (inputBuffer && bytes >= INPUT_LEAST && bytes <= INPUT_MOST && !inputBufferUsed.exchange(true)) {
    memset(inputBuffer, 0, bytes);
    return inputBuffer;
  }

  void * p =
      heap_caps_calloc_prefer(n, size, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!p && bytes) {
    ++tlsFailures;
    if (bytes > tlsFailedBytes) tlsFailedBytes = bytes;
  }
  return p;
}

static void tlsFree(void * ptr) {
  if (ptr && ptr == inputBuffer)
    inputBufferUsed = false;
  else
    heap_caps_free(ptr);
}

void githubReserve() {
  // CONFIG_MBEDTLS_CUSTOM_MEM_ALLOC: mbedTLS uses these once they are set (it used calloc and free)
  mbedtls_platform_set_calloc_free(tlsCalloc, tlsFree);
  if (!inputBuffer && !heap_caps_get_total_size(MALLOC_CAP_SPIRAM))
    inputBuffer = heap_caps_malloc(INPUT_MOST, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
}

static bool clockSet() { return time(nullptr) > 1700000000; }  // after November 2023

bool githubClock(int timeoutMs) {
  if (clockSet()) return true;
  static bool started = false;
  if (!started) {
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org");
    sntp_init();
    started = true;
  }
  for (int waited = 0; waited < timeoutMs && !clockSet(); waited += 100) vTaskDelay(pdMS_TO_TICKS(100));
  return clockSet();
}

static void sample(HttpsStats & s) {
  uint32_t f = esp_get_free_heap_size(), i = heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
           b = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!s.lowestFree || f < s.lowestFree) s.lowestFree = f;
  if (!s.lowestInternal || i < s.lowestInternal) s.lowestInternal = i;
  if (!s.lowestBlock || b < s.lowestBlock) s.lowestBlock = b;
}

static std::string hexError(const char * what, esp_err_t e) {
  char t[64];
  snprintf(t, sizeof(t), "%s 0x%x", what, (unsigned)e);
  return t;
}

bool httpsGet(std::string const & url, const char * accept, std::function<bool(const uint8_t *, size_t)> const & sink,
              HttpsStats & stats, std::string & error) {
  int64_t start = esp_timer_get_time();
  sample(stats);
  tlsFailures = 0;
  tlsFailedBytes = 0;
  esp_http_client_config_t c = {};
  c.url = url.c_str();
  c.crt_bundle_attach = esp_crt_bundle_attach;
  c.user_agent = USER_AGENT;
  c.timeout_ms = 15000;
  c.buffer_size = 2048;
  c.buffer_size_tx = 1024;
  esp_http_client_handle_t h = esp_http_client_init(&c);
  if (!h) {
    error = "no memory for the client";
    return false;
  }
  if (accept) esp_http_client_set_header(h, "Accept", accept);
  bool ok = false;
  // only while it runs, and in PSRAM where there is one: not 2 KB of static RAM for the whole WiFi mode
  const size_t PIECE = 2048;
  uint8_t * piece = (uint8_t *)heap_caps_malloc_prefer(PIECE, 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT,
                                                       MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (!piece) {
    esp_http_client_cleanup(h);
    error = "no memory for the buffer";
    return false;
  }
  for (int hops = 0; hops < 5; ++hops) {
    esp_err_t e = esp_http_client_open(h, 0);
    sample(stats);
    if (e != ESP_OK) {
      error = hexError("connect", e);
      // what failed: the memory of TLS (and whether the reserved buffer was free), or the network
      char why[96];
      snprintf(why, sizeof(why), " (errno %d, TLS memory not given %u times, up to %u bytes, reserve %s)",
               esp_http_client_get_errno(h), (unsigned)tlsFailures, (unsigned)tlsFailedBytes,
               !inputBuffer      ? "none"
               : inputBufferUsed ? "in use"
                                 : "free");
      error += why;
      break;
    }
    int64_t length = esp_http_client_fetch_headers(h);
    stats.length = length > 0 ? (uint32_t)length : 0;
    stats.status = esp_http_client_get_status_code(h);
    if (stats.status == 301 || stats.status == 302 || stats.status == 303 || stats.status == 307 ||
        stats.status == 308) {
      // the body of a redirection is read and dropped, then the new address is opened
      while (esp_http_client_read(h, (char *)piece, PIECE) > 0) {}
      esp_http_client_set_redirection(h);
      continue;
    }
    if (stats.status != 200) {
      error = "HTTP " + std::to_string(stats.status);
      break;
    }
    ok = true;
    for (;;) {
      int n = esp_http_client_read(h, (char *)piece, PIECE);
      if (n < 0) {
        error = "read";
        ok = false;
        break;
      }
      if (n == 0) break;
      stats.bytes += n;
      sample(stats);
      if (!sink(piece, n)) {
        error = "stopped";
        ok = false;
        break;
      }
    }
    break;
  }
  esp_http_client_close(h);
  esp_http_client_cleanup(h);
  heap_caps_free(piece);
  stats.ms = (esp_timer_get_time() - start) / 1000;
  return ok;
}

bool githubReleases(std::string const & repo, int count, std::vector<Release> & out, HttpsStats & stats,
                    std::string & error) {
  ReleaseParser p;
  std::string url = "https://api.github.com/repos/" + repo + "/releases?per_page=" + std::to_string(count);
  bool ok = httpsGet(
      url, "application/vnd.github+json",
      [&](const uint8_t * d, size_t n) {
        p.feed((const char *)d, n);
        return true;
      },
      stats, error);
  if (ok && !p.ok()) {
    ok = false;
    error = "unexpected answer";
  }
  if (ok) out = p.releases;
  return ok;
}

struct Job {
  std::function<void()> const * work;
  SemaphoreHandle_t done;
};

static void jobTask(void * arg) {
  Job * j = (Job *)arg;
  (*j->work)();
  xSemaphoreGive(j->done);
  vTaskDelete(nullptr);
}

void runWithTlsStack(std::function<void()> const & job) {
  Job j = { &job, xSemaphoreCreateBinary() };
  if (!j.done) return;
  // on core 0, with WiFi: core 1 generates the picture in an interrupt (FabGL), which TLS
  // work there could delay (flicker)
  if (xTaskCreatePinnedToCore(jobTask, "github", TLS_STACK, &j, 5, nullptr, 0) == pdPASS)
    xSemaphoreTake(j.done, portMAX_DELAY);
  else
    LOG("github: no memory for the task, internal RAM %u free, largest block %u",
        (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
        (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  vSemaphoreDelete(j.done);
}
