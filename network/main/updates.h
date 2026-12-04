// Versions from GitHub in the network app: looks through the repositories of loader.ini in a task
// of its own (TLS needs its stack), keeps what it found, and gets one of them on request:
// emulator files go to their folder, the loader and this app are installed (update.h). Only offers
// from the last search can be downloaded, so the board never fetches an address given from outside.
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "offers.h"

struct UpdateSettings {
  std::string loaderRepo;
  std::string emulatorRepo[3];  // espectrum, cpcesp, mspx; empty: none
  bool prereleases = false;
};
void updatesConfigure(UpdateSettings const & s);

enum ScanState { SCAN_NONE, SCAN_RUNNING, SCAN_DONE };
void updatesScan();  // starts a search in the background, unless one is running
ScanState updatesState();
struct ScanResult {
  std::vector<Offer> offers;           // by target, newest first
  std::vector<std::string> errors;     // "<repo>: <what failed>"
  int fresh = 0;                       // offers that are new
  uint32_t serial = 0;                 // changes with each search
};
ScanResult updatesResult();

enum GetResult { GET_SAVED, GET_LOADER_INSTALLED, GET_NETWORK_SAVED, GET_FAILED };
// downloads offer 'index' of the last search, checking its SHA-256, and saves or installs it.
// Blocks (the work runs in the TLS task). progress: bytes so far and total; error: why it failed
GetResult updatesGet(size_t index, std::function<void(uint32_t done, uint32_t total)> const & progress,
                     std::string & error);
