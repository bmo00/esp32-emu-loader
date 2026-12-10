#include "stats.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp32/clk.h"
#include "logger.h"

std::string shortSize(uint32_t bytes) {
  char t[16];
  if (bytes >= 1024 * 1024)
    snprintf(t, sizeof(t), "%u.%uM", (unsigned)(bytes >> 20), (unsigned)((bytes % (1024 * 1024)) * 10 >> 20));
  else
    snprintf(t, sizeof(t), "%uK", (unsigned)((bytes + 512) / 1024));
  return t;
}

// The run time of the idle task of each core at the previous call, and when it was
static uint32_t lastIdle[2];
static int64_t lastAt;

SysStats sysStats() {
  SysStats s = {};
  const uint32_t INTERNAL = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  s.ramFree = heap_caps_get_free_size(INTERNAL);
  s.ramLargest = heap_caps_get_largest_free_block(INTERNAL);
  s.ramMin = heap_caps_get_minimum_free_size(INTERNAL);
  s.psram = heap_caps_get_total_size(MALLOC_CAP_SPIRAM) > 0;
  s.psFree = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
  s.psLargest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
  s.mhz = esp_clk_cpu_freq() / 1000000;
  s.cpu[0] = s.cpu[1] = -1;
  s.stackFree[0] = s.stackFree[1] = UINT32_MAX;

  // the tasks for a moment, with their run time (esp_timer microseconds) and stack left (bytes)
  UBaseType_t n = uxTaskGetNumberOfTasks() + 2;
  TaskStatus_t * tasks = (TaskStatus_t *)malloc(n * sizeof(TaskStatus_t));
  if (!tasks) return s;
  uint32_t total = 0;
  n = uxTaskGetSystemState(tasks, n, &total);
  s.tasks = n;
  int64_t now = esp_timer_get_time();
  uint32_t idle[2] = { 0, 0 };
  for (UBaseType_t i = 0; i < n; ++i) {
    TaskStatus_t const & t = tasks[i];
    if (strncmp(t.pcTaskName, "IDLE", 4) == 0) {
      int core = t.pcTaskName[4] == '1';
      idle[core] = t.ulRunTimeCounter;
      continue;  // their stacks are sized by ESP-IDF and never run out
    }
    uint32_t left = t.usStackHighWaterMark;  // bytes in ESP-IDF
    for (int k = 0; k < 2; ++k)
      if (left < s.stackFree[k]) {
        if (k == 0) {
          s.stackFree[1] = s.stackFree[0];
          s.stackName[1] = s.stackName[0];
        }
        s.stackFree[k] = left;
        s.stackName[k] = t.pcTaskName[0] ? t.pcTaskName : "?";  // some libraries leave it empty
        break;
      }
  }
  free(tasks);
  if (lastAt && now > lastAt)
    for (int c = 0; c < 2; ++c) {
      int64_t busy = 100 - (int64_t)(uint32_t)(idle[c] - lastIdle[c]) * 100 / (now - lastAt);
      s.cpu[c] = busy < 0 ? 0 : busy > 100 ? 100 : (int)busy;
    }
  memcpy(lastIdle, idle, sizeof(idle));
  lastAt = now;
  return s;
}

static int worst(int a, int b) { return a > b ? a : b; }

int ramLevel(SysStats const & s) {
  int level = s.ramFree < 20 * 1024 ? 2 : s.ramFree < 40 * 1024 ? 1 : 0;
  level = worst(level, s.ramLargest < 8 * 1024 ? 2 : s.ramLargest < 16 * 1024 ? 1 : 0);
  return worst(level, s.ramMin < 10 * 1024 ? 2 : s.ramMin < 20 * 1024 ? 1 : 0);
}

int cpuLevel(SysStats const & s) {
  int most = worst(s.cpu[0], s.cpu[1]);
  return most >= 90 ? 2 : most >= 70 ? 1 : 0;
}

int stackLevel(SysStats const & s) { return s.stackFree[0] < 512 ? 2 : s.stackFree[0] < 1024 ? 1 : 0; }

static std::string jsonText(std::string const & s) {
  std::string out = "\"";
  for (char c : s)
    if (c == '"' || c == '\\')
      out += std::string("\\") + c;
    else if ((unsigned char)c >= 0x20)
      out += c;
  return out + "\"";
}

std::string sysStatsJson(SysStats const & s) {
  char t[320];
  snprintf(t, sizeof(t),
           "{\"ram\":%u,\"ramLargest\":%u,\"ramMin\":%u,\"psram\":%s,\"ps\":%u,\"psLargest\":%u,\"cpu\":[%d,%d],"
           "\"mhz\":%d,\"tasks\":%d,\"levels\":[%d,%d,%d],\"stacks\":[",
           (unsigned)s.ramFree, (unsigned)s.ramLargest, (unsigned)s.ramMin, s.psram ? "true" : "false",
           (unsigned)s.psFree, (unsigned)s.psLargest, s.cpu[0], s.cpu[1], s.mhz, s.tasks, ramLevel(s), cpuLevel(s),
           stackLevel(s));
  std::string out = t;
  for (int k = 0; k < 2; ++k) {
    if (s.stackName[k].empty()) continue;
    if (k && !s.stackName[0].empty()) out += ",";
    out += "{\"name\":" + jsonText(s.stackName[k]) + ",\"free\":" + std::to_string((unsigned)s.stackFree[k]) + "}";
  }
  return out + "]}";
}

void logMemory(const char * where) {
  const uint32_t INTERNAL = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
  LOG("memory, %s: internal %u free, largest %u, lowest %u; PSRAM %u free of %u", where,
      (unsigned)heap_caps_get_free_size(INTERNAL), (unsigned)heap_caps_get_largest_free_block(INTERNAL),
      (unsigned)heap_caps_get_minimum_free_size(INTERNAL), (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM),
      (unsigned)heap_caps_get_total_size(MALLOC_CAP_SPIRAM));
  UBaseType_t n = uxTaskGetNumberOfTasks() + 2;
  TaskStatus_t * tasks = (TaskStatus_t *)malloc(n * sizeof(TaskStatus_t));
  if (!tasks) return;
  n = uxTaskGetSystemState(tasks, n, nullptr);
  std::string stacks;  // a line of the log holds some 8 tasks
  for (UBaseType_t i = 0; i < n; ++i) {
    char one[40];
    snprintf(one, sizeof(one), " %s=%u", tasks[i].pcTaskName[0] ? tasks[i].pcTaskName : "?",
             (unsigned)tasks[i].usStackHighWaterMark);
    stacks += one;
    if (stacks.size() > 130 || i == n - 1) {
      LOG("stack left:%s", stacks.c_str());
      stacks.clear();
    }
  }
  free(tasks);
}
