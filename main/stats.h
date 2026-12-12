// Live figures of the board, for the diagnosis panel (X on the screen) and /api/stats of the web page:
// internal memory, PSRAM, load of each core and the two tasks closest to the end of their stack.
#pragma once
#include <stdint.h>
#include <string>

struct SysStats {
  uint32_t ramFree, ramLargest, ramMin;  // internal memory: free, largest block, lowest since start
  bool psram;
  uint32_t psFree, psLargest;
  int cpu[2];  // load of each core in %, -1 until there are two samples
  int mhz;
  std::string stackName[2];  // the two tasks with the least stack left, the least first
  uint32_t stackFree[2];
  int tasks;  // tasks running
};

// Takes the figures now; the load is measured since the previous call
SysStats sysStats();

// "112K", "3.9M": a size in a few characters
std::string shortSize(uint32_t bytes);

// How worrying a figure is: 0 fine, 1 tight (amber), 2 short (red)
int ramLevel(SysStats const & s);
int cpuLevel(SysStats const & s);
int stackLevel(SysStats const & s);

// A line in the log with the memory now and the stack left of every task: `where` says when
void logMemory(const char * where);

// The figures as JSON, for the web page
std::string sysStatsJson(SysStats const & s);
