// Web page and API for the firmware files, without password (API in docs/en/technical.md):
//   GET  /                       the page (page.html)
//   GET  /api/info               version, language, free space, emulators
//   GET  /api/list?emu=E         files of an emulator
//   POST /api/upload?path=P&mtime=T[&replace=1]   body: the file
//   POST /api/delete?path=P
//   POST /api/rename?path=P&to=Q
//   GET  /api/download?path=P
//   GET  /api/log                /loader.old.log and /loader.log, for diagnosis
//   GET  /api/github/scan[?peek=1]  versions on GitHub (updates.h): searches; peek, the last result
//   POST /api/github/get?id=N    downloads offer N of the last search and saves or installs it
//   GET  /api/github/test?repo=owner/repo[&asset=text][&save=1][&count=N]
//                                HTTPS test: lists releases, downloads one file and checks it
//   POST /api/system?mtime=T     body: loader-<v>.bin (update.h)
//   POST /api/boot?path=P[&entry=E]&then=boot|flash  flashes a version at the next start of the menu
//   POST /api/log                deletes the log files
//   GET  /api/sd?op=list&dir=D | op=get&path=P     the whole card (not changed inside /.loader):
//   POST /api/sd?op=upload|mkdir|delete|rename&path=P[&to=Q]   explorer of the page
//   GET  /api/db                 the fingerprint database: [sha256, emulator, version, official, origin]...
//   GET  /api/shots[?name=N]     screenshots: the list, or one; POST /api/shots?name=N deletes it
//   GET  /api/settings           settings of loader.ini; POST with key=value changes and saves them
// Paths are relative to /.loader/firmwares (files.h). Errors: JSON {"error": "<code>"}.
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#include "net_i18n.h"

struct Event {
  NStr what;
  std::string name;
};

struct Activity {
  NStr doing = N_COUNT;  // N_RECEIVING or N_UPDATING with a progress bar, N_COUNT if idle
  std::string name;      // of the file
  uint32_t done = 0, total = 0;
  int64_t startedMs = 0;      // when this transfer started, for its speed
  bool restart = false;       // a new loader is on the card: back to the menu to install it
  std::vector<Event> events;  // newest last, a few
  uint32_t serial = 0;        // changes with every update
};

// cardKHz: clock to mount the card again with if it stops answering
bool webStart(Lang lang, int cardKHz);
void webSetBoard(std::string const & name);  // shown on the page, empty if unknown
void webSetPsram(int kb);                    // PSRAM of the board, for images that need it
struct Config;
void webSetConfig(Config * c);                    // the settings the page can change (/api/settings)
void webSetUpdateRepo(std::string const & repo);  // default of /api/github/test
void webStop();                                   // waits for the request in progress
Activity webActivity();
// The card is shared with the screen task (loader.ini)
void cardLock();
void cardUnlock();
