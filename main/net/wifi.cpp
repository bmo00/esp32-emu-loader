#include "wifi.h"

#include <algorithm>
#include <mutex>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <vector>

#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "mdns.h"

#include "logger.h"

static std::mutex lock;
static WifiStatus status;
static int attempts = 0;
static bool scanning = false;  // no reconnection while a scan runs
static esp_netif_t *sta = nullptr, *ap = nullptr;

static const int ATTEMPTS = 5;  // before giving up on a network never joined
// Protected management frames (802.11w): not offered unless the network cannot be joined without them
// (WPA3 asks for them). Where they are optional the board took them, and some access points then made
// it drop the connection every few minutes (reason 209, SA query timeout: every 360 s on a MikroTik
// with WPA2), which cut a transfer in progress.
static bool protectedFrames = false;
static bool retryProtected = false;  // asked by the event handler, done by wifiStatus()
static std::string joinPassword;

// Lines for the log, written by wifiStatus() in the task that asks: the events run in the task of the
// event loop of ESP-IDF, whose small stack writing to the card used up (180 bytes were left)
static std::vector<std::string> pending;
static void note(const char * format, ...) {
  char line[128];
  va_list args;
  va_start(args, format);
  vsnprintf(line, sizeof(line), format, args);
  va_end(args);
  if (pending.size() < 8) pending.push_back(line);
}

static void onEvent(void *, esp_event_base_t base, int32_t id, void * data) {
  std::lock_guard<std::mutex> g(lock);
  if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
    if (status.state == WIFI_CONNECTING) esp_wifi_connect();
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    status.reason = ((wifi_event_sta_disconnected_t *)data)->reason;
    status.ip.clear();
    if (status.state == WIFI_CONNECTED) {
      status.state = WIFI_CONNECTING;
      status.lost = true;
      attempts = 0;
      note("wifi: connection lost, reason %d", status.reason);
    }
    if (status.state != WIFI_CONNECTING || scanning) return;
    // once connected it keeps trying; a network never joined is given up after a few attempts
    if (status.lost || ++attempts < ATTEMPTS)
      esp_wifi_connect();
    else if (!protectedFrames) {
      // the network may ask for protected management frames: once more, with them
      retryProtected = true;
      note("wifi: %s not joined (reason %d), trying with protected management frames", status.ssid.c_str(),
           status.reason);
    } else {
      status.state = WIFI_FAILED;
      note("wifi: could not join %s, reason %d", status.ssid.c_str(), status.reason);
    }
  } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    char ip[16];
    esp_ip4addr_ntoa(&((ip_event_got_ip_t *)data)->ip_info.ip, ip, sizeof(ip));
    status.ip = ip;
    status.state = WIFI_CONNECTED;
    status.lost = false;
    attempts = 0;
    note("wifi: joined %s, address %s", status.ssid.c_str(), ip);
  }
}

bool wifiBegin(std::string const & hostname) {
  if (esp_netif_init() != ESP_OK || esp_event_loop_create_default() != ESP_OK) return false;
  sta = esp_netif_create_default_wifi_sta();
  ap = esp_netif_create_default_wifi_ap();
  esp_netif_set_hostname(sta, hostname.c_str());
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  cfg.nvs_enable = 0;  // the NVS partition belongs to the emulator
  // The static TX buffers are internal RAM with PSRAM too, 1.6 KB each: 4 instead of 16, which gave
  // the same transfer speed (measured with 16, 8 and 4: about 125 KB/s down and 60 to 90 up)
  cfg.static_tx_buf_num = 4;
  // Without PSRAM every other buffer of the WiFi is internal RAM as well, where the picture already
  // takes 77 KB: fewer of them
  if (!heap_caps_get_total_size(MALLOC_CAP_SPIRAM)) {
    // not 0: with static TX buffers every packet of lwIP and of the WPA handshake waits in this queue,
    // and without it the board never joined a network with a password (reason 15, handshake timeout).
    // Each one takes 1.7 KB when the WiFi starts: the 16 that menuconfig has as the least left too
    // little for HTTPS
    cfg.cache_tx_buf_num = 4;
    cfg.dynamic_rx_buf_num = 6;
    cfg.ampdu_rx_enable = 0;
    cfg.mgmt_sbuf_num = 10;
  }
  size_t before = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
  esp_err_t e = esp_wifi_init(&cfg);
  LOG("wifi: init %s, internal RAM %u -> %u free, largest block %u", e == ESP_OK ? "ok" : "failed", (unsigned)before,
      (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
      (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
  if (e != ESP_OK) {
    LOG("wifi: init failed, 0x%x", (unsigned)e);
    return false;
  }
  esp_wifi_set_storage(WIFI_STORAGE_RAM);
  esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, onEvent, nullptr);
  esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, onEvent, nullptr);
  if (mdns_init() == ESP_OK) {
    mdns_hostname_set(hostname.c_str());
    mdns_instance_name_set("Emu Loader ESP32");
    mdns_service_add(nullptr, "_http", "_tcp", 80, nullptr, 0);
  }
  return true;
}

static void join(std::string const & ssid, std::string const & password, bool withProtectedFrames) {
  esp_wifi_stop();
  {
    std::lock_guard<std::mutex> g(lock);
    status = WifiStatus();
    status.state = WIFI_CONNECTING;
    status.ssid = ssid;
    attempts = 0;
    protectedFrames = withProtectedFrames;
    retryProtected = false;
    joinPassword = password;
  }
  wifi_config_t c = {};
  strlcpy((char *)c.sta.ssid, ssid.c_str(), sizeof(c.sta.ssid));
  strlcpy((char *)c.sta.password, password.c_str(), sizeof(c.sta.password));
  c.sta.threshold.authmode = WIFI_AUTH_OPEN;  // any security the network offers
  c.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;  // finds hidden networks too
  c.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
  esp_wifi_set_mode(WIFI_MODE_STA);
  esp_wifi_set_config(WIFI_IF_STA, &c);
  if (!withProtectedFrames) esp_wifi_disable_pmf_config(WIFI_IF_STA);  // after the settings, before the start
  esp_wifi_set_ps(WIFI_PS_NONE);                                       // faster transfers
  LOG("wifi: joining %s%s", ssid.c_str(), withProtectedFrames ? " with protected management frames" : "");
  esp_wifi_start();  // connects on WIFI_EVENT_STA_START
}

void wifiJoin(std::string const & ssid, std::string const & password) { join(ssid, password, false); }

void wifiAccessPoint(std::string const & password) {
  esp_wifi_stop();
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
  char name[33];
  snprintf(name, sizeof(name), "esp32loader-%02X%02X", mac[4], mac[5]);
  wifi_config_t c = {};
  strlcpy((char *)c.ap.ssid, name, sizeof(c.ap.ssid));
  c.ap.ssid_len = strlen(name);
  strlcpy((char *)c.ap.password, password.c_str(), sizeof(c.ap.password));
  c.ap.authmode = WIFI_AUTH_WPA2_PSK;
  c.ap.channel = 6;
  c.ap.max_connection = 4;
  esp_wifi_set_mode(WIFI_MODE_AP);
  esp_wifi_set_config(WIFI_IF_AP, &c);
  esp_wifi_start();
  esp_netif_ip_info_t info;
  char ip[16] = "192.168.4.1";
  if (esp_netif_get_ip_info(ap, &info) == ESP_OK) esp_ip4addr_ntoa(&info.ip, ip, sizeof(ip));
  std::lock_guard<std::mutex> g(lock);
  status = WifiStatus();
  status.state = WIFI_ACCESS_POINT;
  status.ssid = name;
  status.ip = ip;
  LOG("wifi: own network %s, address %s", name, ip);
}

std::vector<Network> wifiScan() {
  WifiState was;
  {
    std::lock_guard<std::mutex> g(lock);
    was = status.state;
    scanning = true;
  }
  // a scan needs the station interface: added to the own network for a moment
  if (was == WIFI_ACCESS_POINT)
    esp_wifi_set_mode(WIFI_MODE_APSTA);
  else if (was == WIFI_OFF || was == WIFI_FAILED) {
    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();
  } else if (was == WIFI_CONNECTING)
    esp_wifi_disconnect();
  std::vector<Network> out;
  wifi_scan_config_t sc = {};
  sc.show_hidden = false;
  if (esp_wifi_scan_start(&sc, true) == ESP_OK) {
    uint16_t n = 32;
    wifi_ap_record_t * rec = new wifi_ap_record_t[n];
    if (esp_wifi_scan_get_ap_records(&n, rec) == ESP_OK)
      for (int i = 0; i < n; ++i) {
        std::string ssid((const char *)rec[i].ssid);
        if (ssid.empty()) continue;
        auto same = std::find_if(out.begin(), out.end(), [&](Network const & x) { return x.ssid == ssid; });
        if (same == out.end())
          out.push_back({ ssid, rec[i].rssi, rec[i].authmode == WIFI_AUTH_OPEN });
        else
          same->rssi = std::max(same->rssi, (int)rec[i].rssi);
      }
    delete[] rec;
  }
  std::sort(out.begin(), out.end(), [](Network const & a, Network const & b) { return a.rssi > b.rssi; });
  if (was == WIFI_ACCESS_POINT) esp_wifi_set_mode(WIFI_MODE_AP);
  {
    std::lock_guard<std::mutex> g(lock);
    scanning = false;
    if (status.state == WIFI_CONNECTING) {
      attempts = 0;
      esp_wifi_connect();
    }
  }
  LOG("wifi: %d networks found", (int)out.size());
  return out;
}

WifiStatus wifiStatus() {
  std::vector<std::string> lines;
  WifiStatus now;
  {
    std::lock_guard<std::mutex> g(lock);
    lines.swap(pending);
    now = status;
  }
  for (auto const & l : lines) LOG("%s", l.c_str());
  // here, not in the event handler: joining stops and starts the WiFi
  bool retry = false;
  std::string password;
  {
    std::lock_guard<std::mutex> g(lock);
    retry = retryProtected;
    password = joinPassword;
  }
  if (retry) join(now.ssid, password, true);
  return now;
}

void wifiEnd() {
  esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, onEvent);
  esp_event_handler_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, onEvent);
  mdns_free();
  esp_wifi_stop();
}
