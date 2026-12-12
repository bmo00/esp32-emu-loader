// PC tests of the parts that do not depend on the ESP32: catalogue, loader.ini and card storage.
#include <algorithm>
#include <sstream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <vector>

#include "nvsedit.h"
#include "nvsread.h"

#include "binfile.h"
#include "btshare.h"
#include "catalog.h"
#include "config.h"
#include "emulators.h"
#include "faultlog.h"
#include "files.h"
#include "fingerprint.h"
#include "flashsync.h"
#include "hid.h"
#include "layout.h"
#include "logos.h"
#include "manifest.h"
#include "menu.h"
#include "net_i18n.h"
#include "offers.h"
#include "osk.h"
#include "pad.h"
#include "releases.h"
#include "sha256.h"
#include "store.h"
#include "versions.h"
#include "video.h"
#include "zipedit.h"

static int failures = 0;
#define CHECK(x)                                                                                                       \
  do {                                                                                                                 \
    if (!(x)) {                                                                                                        \
      printf("FAIL line %d: %s\n", __LINE__, #x);                                                                      \
      ++failures;                                                                                                      \
    }                                                                                                                  \
  } while (0)

static void write(std::string const & path, std::string const & data) {
  FILE * f = fopen(path.c_str(), "wb");
  if (!f) {
    printf("cannot write %s\n", path.c_str());
    exit(2);
  }
  fwrite(data.data(), 1, data.size(), f);
  fclose(f);
}

static std::string read(std::string const & path) {
  std::string s;
  FILE * f = fopen(path.c_str(), "rb");
  if (!f) return s;
  int c;
  while ((c = fgetc(f)) != EOF) s += (char)c;
  fclose(f);
  return s;
}

static bool exists(std::string const & path) {
  struct stat st;
  return stat(path.c_str(), &st) == 0;
}

// Versions of an emulator folder, in menu order, separated by '|'
static std::string order(std::vector<Emulator> const & list, const char * key) {
  std::string s;
  for (auto const & e : list)
    if (e.key == key)
      for (auto const & v : e.versions) s += (s.empty() ? "" : "|") + v.version;
  return s;
}

static void files(std::string const & dir, const char * prefix, const char * list) {
  std::stringstream in(list);
  std::string v;
  while (std::getline(in, v, '|')) write(dir + "/" + prefix + v + ".bin", "x");
}

static void testCatalog() {
  createFolders();
  std::string emu = SD_ROOT "/.loader/firmwares";
  CHECK(exists(emu + "/espectrum") && exists(emu + "/cpcesp") && exists(emu + "/mspx"));
  mkdir((emu + "/espectrum/Releases").c_str(), 0777);
  mkdir((emu + "/espectrum/Prereleases").c_str(), 0777);
  const char * pre = "1.0beta1|1.0beta2|1.0beta3|1.0beta4|1.0beta5.1|1.0beta5.2|1.0beta5.3|1.0beta5|1.0rc1|"
                     "1.0rc1.1.villena|1.0rc1.villena|1.0rc2|1.0rc2.pr1|1.0rc2.pr3|1.0rc2.pr3.1|1.0rc3|1.3.pr3|1."
                     "3.pr6|1.4.pr1|1.5.pr1|1.5.pr2|"
                     "1.5.pr3|1.5.pr4|1.5.rc1|1.5.rc2.1|1.5.rc3|1.5.rc4|1.5.rc5|1.5.rc6";
  files(emu + "/espectrum/Prereleases", "ESPectrum.", pre);
  files(emu + "/espectrum/Releases", "ESPectrum.", "1.0|1.1|1.2|1.3.2|1.4.11");
  write(emu + "/espectrum/Prereleases/firmware-1.4pr2-1.4pr3.upg", "x");
  files(emu + "/cpcesp", "CPCESP.",
        "0.84.1 alpha|0.85|0.85.pr1|0.85.pr2|0.85.pr3|0.86.pr1|0.90.pr1.1|0.90.pr1.2|"
        "0.90.pr1|0.90.pr2|0.90.pr3|0.90.pr4|0.90.pr5|0.90.pr8|0.90.pr9");
  write(emu + "/cpcesp/CPCESP 0.84.bin", "x");
  files(emu + "/mspx", "MSPX.", "0.1.alpha|0.27.683.1.alpha|0.27.683.alpha");

  std::vector<Emulator> list = scanCatalog();
  CHECK(list.size() == 3);
  CHECK(list[0].key == "espectrum" && list[1].key == "cpcesp" && list[2].key == "mspx");
  CHECK(order(list, "espectrum") ==
        "1.5.rc6|1.5.rc5|1.5.rc4|1.5.rc3|1.5.rc2.1|1.5.rc1|1.5.pr4|1.5.pr3|1.5.pr2|1.5.pr1|1.4.11|1.4pr3|1.4.pr1|1.3.2|"
        "1.3.pr6|1.3.pr3|1.2|1.1|1.0|1.0rc3|1.0rc2|1.0rc2.pr3.1|1.0rc2.pr3|1.0rc2.pr1|1.0rc1.1.villena|1.0rc1|1."
        "0rc1.villena|1.0beta5.3|"
        "1.0beta5.2|1.0beta5.1|1.0beta5|1.0beta4|1.0beta3|1.0beta2|1.0beta1");
  CHECK(order(list, "cpcesp") ==
        "0.90.pr9|0.90.pr8|0.90.pr5|0.90.pr4|0.90.pr3|0.90.pr2|0.90.pr1.2|0.90.pr1.1|0.90.pr1|0.86.pr1|0.85|"
        "0.85.pr3|0.85.pr2|0.85.pr1|0.84.1 alpha|0.84");
  CHECK(order(list, "mspx") == "0.27.683.1.alpha|0.27.683.alpha|0.1.alpha");
  CHECK(list[0].versions[defaultVersion(list[0])].version == "1.4.11");
  CHECK(list[1].versions[defaultVersion(list[1])].version == "0.85");
  CHECK(list[2].versions[defaultVersion(list[2])].version == "0.27.683.1.alpha");
  CHECK(list[2].versions[0].stage == STAGE_ALPHA && list[0].versions[defaultVersion(list[0])].stage == STAGE_RELEASE);
  // an update file named after its jump installs the last version
  Version const & jump = list[0].versions[11];
  CHECK(jump.version == "1.4pr3" && jump.app() && jump.stage == STAGE_PRERELEASE);
  CHECK(jump.id == "espectrum/firmware-1.4pr2-1.4pr3" && !list[0].versions[10].app());
  // one named as the images, and one without a version that takes the one of its folder
  mkdir((emu + "/espectrum/Patreon").c_str(), 0777);
  mkdir((emu + "/espectrum/Patreon/1.5.pr3").c_str(), 0777);
  write(emu + "/espectrum/Patreon/1.5.pr3/firmware.upg", "x");
  write(emu + "/espectrum/ESPectrum.1.4.15.upg", "x");
  write(emu + "/espectrum/firmware.upg", "x");
  {
    std::vector<Emulator> more = scanCatalog();
    std::string got;
    for (auto const & v : more[0].versions)
      if (v.app()) got += v.version + "=" + v.id + "|";
    CHECK(
        got ==
        "1.5.pr3=espectrum/1.5.pr3.firmware|1.4.15=espectrum/ESPectrum.1.4.15|1.4pr3=espectrum/firmware-1.4pr2-1.4pr3|"
        "firmware=espectrum/firmware|");
  }
  remove((emu + "/espectrum/Patreon/1.5.pr3/firmware.upg").c_str());
  rmdir((emu + "/espectrum/Patreon/1.5.pr3").c_str());
  rmdir((emu + "/espectrum/Patreon").c_str());
  remove((emu + "/espectrum/ESPectrum.1.4.15.upg").c_str());
  remove((emu + "/espectrum/firmware.upg").c_str());

  // a file in a subfolder joins the same emulator
  mkdir(SD_ROOT "/.loader/firmwares/cpcesp/Betas", 0777);
  write(SD_ROOT "/.loader/firmwares/cpcesp/Betas/CPCESP.1.1.beta2.bin", "x");
  list = scanCatalog();
  CHECK(list.size() == 3 && list[1].key == "cpcesp" && list[1].versions.size() == 17);
  CHECK(list[1].versions[0].version == "1.1.beta2" && list[1].versions[0].stage == STAGE_BETA);
  CHECK(list[1].versions[0].id == "cpcesp/CPCESP.1.1.beta2");
  remove(SD_ROOT "/.loader/firmwares/cpcesp/Betas/CPCESP.1.1.beta2.bin");
  list = scanCatalog();
  CHECK(list[1].versions[0].id == "cpcesp/CPCESP.0.90.pr9");
  CHECK(emulatorKey(list[1].versions[0].id) == "cpcesp");

  // a partition table with SPIFFS marks the image as not compatible
  std::string old(0x8040, '\0');
  const char entry[4] = { (char)0xAA, 0x50, 0x01, (char)0x82 };
  old.replace(0x8000, 4, entry, 4);
  write(emu + "/mspx/MSPX.0.0.1.bin", old);
  list = scanCatalog();
  CHECK(!isCompatible(list[2].versions.back()));
  CHECK(isCompatible(list[2].versions.front()));
  // blocked only when the program uses SPIFFS (ESPectrum 1.0 betas), not when it keeps the partition
  // in its table without mounting it (1.0 rc2, rc3, 1.0); not read yet: blocked
  Version const & spiffs = list[2].versions.back();
  CHECK(spiffs.compat == COMPAT_SPIFFS && spiffs.features < 0 && layoutBlocked(spiffs) &&
        problem(spiffs) == PROBLEM_LAYOUT);
  spiffs.features = FEATURE_USES_SPIFFS;
  CHECK(layoutBlocked(spiffs));
  spiffs.features = 0;
  CHECK(!layoutBlocked(spiffs) && problem(spiffs) == PROBLEM_NONE);
  spiffs.features = -1;
  // an image that cannot be read now (gone, no memory to decompress it) is not marked unusable
  Version gone = list[2].versions.front();
  gone.path += ".gone";
  gone.compat = -1;
  CHECK(isCompatible(gone) && gone.compat == -1);
}

static void testConfig() {
  Config c;
  c.load();
  CHECK(exists(SD_ROOT "/loader.ini") && c.created && c.videoAuto && c.verify && c.scanSeconds == 3);
  Config c2;
  c2.load();
  CHECK(!c2.created);
  CHECK(c.autoboot == 3 && c.video == VIDEO_VGA && c.lang == LANG_EN && !c.log && c.videoTry < 0);
  // the file created is the reference of the release, and its values are the defaults
  CHECK(read(SD_ROOT "/loader.ini") == read("tools/loader.ini.example"));
  Config fresh;
  CHECK(c.videoSync == fresh.videoSync && c.compositeSync == fresh.compositeSync &&
        c.joystickSync == fresh.joystickSync && c.easterEggs == fresh.easterEggs &&
        c.startMsgOff == fresh.startMsgOff && c.loaderOffer == fresh.loaderOffer &&
        c.updateCheck == fresh.updateCheck && c.updatePrereleases == fresh.updatePrereleases &&
        c.bluetooth == fresh.bluetooth && c.screensaver == fresh.screensaver && c.filter == fresh.filter);
  for (int e = 0; e < 3; ++e)
    CHECK(c.emulatorWeb[e] == fresh.emulatorWeb[e] && c.emulatorRepo[e] == fresh.emulatorRepo[e]);

  write(SD_ROOT "/loader.ini",
        "; my note\r\n[loader]\r\n autoboot = 8 ; slow TV\r\nVIDEO=CRT384\r\nlanguage=es\r\nlog=1\r\n");
  Config d;
  d.load();
  CHECK(d.autoboot == 8 && d.video == V_CRT384 && !d.videoAuto && d.lang == LANG_ES && d.log);

  // saved line by line: lines longer than the piece read at a time, and a last one without its end
  {
    std::string longLine = "; " + std::string(300, 'x');
    write(SD_ROOT "/loader.ini", longLine + "\nautoboot=8\n; untouched =\nlanguage=es");
    Config s;
    s.load();
    s.autoboot = 5;
    CHECK(s.save());
    std::string saved = read(SD_ROOT "/loader.ini");
    CHECK(saved.compare(0, longLine.size() + 1, longLine + "\n") == 0);
    CHECK(saved.find("\nautoboot=5\n; untouched =\nlanguage=es\n") != std::string::npos);
    CHECK(!exists(SD_ROOT "/loader.tmp"));
    write(SD_ROOT "/loader.ini",
          "; my note\r\n[loader]\r\n autoboot = 8 ; slow TV\r\nVIDEO=CRT384\r\nlanguage=es\r\nlog=1\r\n");
  }
  d.videoTry = VIDEO_VGA;
  CHECK(d.save());
  Config e;
  e.load();
  CHECK(e.videoTry == VIDEO_VGA && e.video == V_CRT384);
  e.videoTry = -1;
  e.lang = LANG_FR;
  CHECK(e.save());
  std::string text = read(SD_ROOT "/loader.ini");
  CHECK(text.find("; my note") != std::string::npos);
  CHECK(text.find("video_try") == std::string::npos);
  CHECK(text.find("language=fr") != std::string::npos);

  write(SD_ROOT "/loader.ini", "autoboot=99999\nvideo=hdmi\nlanguage=xx\n");
  Config f;
  f.load();
  CHECK(f.autoboot == 600 && f.video == VIDEO_VGA && f.videoAuto &&
        f.lang == LANG_EN);  // video=hdmi: invalid, stays auto

  write(SD_ROOT "/loader.ini", "video=CRT768\nvideo_sync=0\n");
  Config h;
  h.load();
  CHECK(h.video == V_CRT768 && !h.videoSync);
  h.videoSync = true;
  CHECK(h.save() && read(SD_ROOT "/loader.ini").find("video_sync=1") != std::string::npos);
  write(SD_ROOT "/loader.ini", "video=AUTO\nscan_seconds=1\n");
  h.load();
  CHECK(h.videoAuto && h.scanSeconds == 2);
  CHECK(h.save() && read(SD_ROOT "/loader.ini").find("video=auto") != std::string::npos);
  h.video = V_CRT384;
  h.videoAuto = false;
  CHECK(h.save() && read(SD_ROOT "/loader.ini").find("video=crt384") != std::string::npos);
  write(SD_ROOT "/loader.ini", "video=vga720x576_50\n");
  h.load();
  CHECK(h.video == V_VGA720X576_50);
  write(SD_ROOT "/loader.ini", "video=4\n");
  h.load();
  CHECK(h.video == V_VGA400_50);
  CHECK(h.save() && read(SD_ROOT "/loader.ini").find("video=vga400_50") != std::string::npos);
  // reset_button_off: off by default, read and written back
  CHECK(!h.resetButtonOff);
  write(SD_ROOT "/loader.ini", "reset_button_off=1\n");
  h.load();
  CHECK(h.resetButtonOff);
  h.resetButtonOff = false;
  CHECK(h.save() && read(SD_ROOT "/loader.ini").find("reset_button_off=0") != std::string::npos);

  CHECK(videoFromKeys(1, 'Q') == V_VGA384_60 && videoFromKeys(3, 'Q') == V_VGA720_60);
  CHECK(videoFromKeys(2, 'W') == V_VGA400_50 && videoFromKeys(1, 'E') == 6 && videoFromKeys(2, 'E') == 7);
  CHECK(videoFromKeys(3, 'E') == V_CRT768 && videoFromKeys(4, 'W') == V_VGA720X576_50 && videoFromKeys(4, 'Q') == -1 &&
        videoFromKeys(0, 'Q') == -1 && videoFromKeys(1, 'Z') == -1);
  CHECK(emulatorVideoMode("cpcesp", "1.0", V_CRT768) == 8 && emulatorVideoMode("cpcesp", "1.0", V_VGA720X576_50) == 9);
  // the easter egg kept in the settings: ESPectrum from 1.5, CPCESP from 1.0
  CHECK(emulatorHasEasterEgg("espectrum", "1.5") && !emulatorHasEasterEgg("espectrum", "1.5.rc6") &&
        !emulatorHasEasterEgg("espectrum", "1.4.15") && emulatorHasEasterEgg("cpcesp", "1.0") &&
        !emulatorHasEasterEgg("cpcesp", "0.90.pr9") && !emulatorHasEasterEgg("mspx", "0.1"));
  {
    // the boot keys of each emulator: ESPectrum 1 VGA 60 Hz, 2 VGA 50 Hz, 3 CRT, Q 4:3; CPCESP as the loader
    int mode = -1, aspect = -1;
    CHECK(emulatorBootKeys("espectrum", "1.5", { 3, 'Q' }, mode, aspect) && mode == 2 && aspect == 0);
    CHECK(emulatorBootKeys("espectrum", "1.4.15", { 1, 'W' }, mode, aspect) && mode == 0 && aspect == 1);
    CHECK(emulatorBootKeys("mspx", "0.1", { 2, 'Q' }, mode, aspect) && mode == 1 && aspect == 0);
    CHECK(!emulatorBootKeys("espectrum", "1.5", { 4, 'W' }, mode, aspect));
    CHECK(emulatorBootKeys("cpcesp", "1.0", { 4, 'W' }, mode, aspect) && mode == 9 && aspect == -1);
    CHECK(emulatorBootKeys("cpcesp", "1.0", { 1, 'E' }, mode, aspect) && mode == 6);
    CHECK(!emulatorBootKeys("cpcesp", "1.0", { 1, 'Z' }, mode, aspect) &&
          !emulatorBootKeys("especcy", "1", { 1, 'Q' }, mode, aspect));
  }
  CHECK(!strcmp(emulatorNamespace("espectrum", "1.4.15"), "storage") &&
        !strcmp(emulatorNamespace("espectrum", "1.4.pr1"), "storage"));
  CHECK(!strcmp(emulatorNamespace("espectrum", "1.5.pr4"), "espectrum") &&
        !strcmp(emulatorNamespace("espectrum", "1.5.rc6"), "espectrum"));
  CHECK(!strcmp(emulatorNamespace("cpcesp", "1.0"), "cpcesp") &&
        !strcmp(emulatorNamespace("mspx", "0.1.alpha"), "espectrum"));
  CHECK(emulatorVideoMode("cpcesp", "0.84", V_CRT384) == -1 &&
        emulatorVideoMode("cpcesp", "0.84.1 alpha", V_CRT768) == 8);
  CHECK(emulatorVideoMode("cpcesp", "0.90.pr9", V_VGA720X576_50) == V_VGA720_50 &&
        emulatorVideoMode("cpcesp", "0.90.pr9", 4) == 4);
  // 1.0.rc1 has no 720x576; 0.90.pr4 to pr8 only 384x288 and 400x300 in VGA
  CHECK(emulatorVideoMode("cpcesp", "1.0.rc1", V_VGA720X576_50) == V_VGA720_50 &&
        emulatorVideoMode("cpcesp", "1.0.rc2", V_VGA720X576_50) == 9);
  CHECK(emulatorVideoMode("cpcesp", "0.90.pr8", V_VGA720_60) == V_VGA384_60 &&
        emulatorVideoMode("cpcesp", "0.90.pr4", V_VGA720X576_50) == V_VGA384_50 &&
        emulatorVideoMode("cpcesp", "0.90.pr5", V_CRT768) == -1 &&
        emulatorVideoMode("cpcesp", "0.90.pr8", V_VGA400_50) == V_VGA400_50 &&
        emulatorVideoMode("cpcesp", "0.90.pr3", V_CRT768) == 8 &&
        emulatorVideoMode("cpcesp", "0.90.pr9", V_CRT768) == 8);
  CHECK(sameReleaseLine("1.5.rc5", "1.5.rc6") && !sameReleaseLine("1.4.15", "1.5.rc6"));
  // the settings of a version are only offered to a later one (launch): the order that decides it
  CHECK(compareVersions("1.5.rc5", "1.5.pr1") > 0 && compareVersions("1.5", "1.5.rc5") > 0 &&
        compareVersions("1.5.pr4", "1.5.rc1") < 0 && compareVersions("1.5.rc5", "1.5.rc6") < 0);
  CHECK(!sameReleaseLine("0.90.pr9", "1.0") && sameReleaseLine("1.0", "1.0.1") && !sameReleaseLine("-", "1.0"));
  CHECK(versionOfId("espectrum/ESPectrum.1.4.15") == "1.4.15" &&
        versionOfId("cpcesp/CPCESP 0.84.1 alpha") == "0.84.1 alpha");
  CHECK(versionBefore("0.90.pr4", "0.90.pr5") && versionBefore("0.90.pr1.2", "0.90.pr5") &&
        versionBefore("0.84.1 alpha", "0.90.pr5") && versionBefore("0.86.pr1", "0.90.pr5"));
  CHECK(!versionBefore("0.90.pr5", "0.90.pr5") && !versionBefore("0.90.pr9", "0.90.pr5") &&
        !versionBefore("0.90", "0.90.pr5") && !versionBefore("1.0", "0.90.pr5") && !versionBefore("-", "1.0"));
  CHECK(std::string(emulatorNamespace("cpcesp", "0.90.pr4")) == "storage" &&
        std::string(emulatorNamespace("cpcesp", "0.84.1 alpha")) == "storage" &&
        std::string(emulatorNamespace("cpcesp", "0.90.pr5")) == "cpcesp" &&
        std::string(emulatorNamespace("cpcesp", "1.0")) == "cpcesp");
  CHECK(releaseBefore("0.84", "0.84.1") && !releaseBefore("0.84.1 alpha", "0.84.1") && !releaseBefore("-", "1.0"));
  CHECK(emulatorVideoMode("espectrum", "1.4.15", V_CRT768) == 2 &&
        emulatorVideoMode("espectrum", "1.4.15", V_VGA720X576_50) == 1);
  CHECK(emulatorVideoMode("espectrum", "1.4.15", V_VGA720_60) == 0 &&
        emulatorVideoMode("espectrum", "1.4.15", V_VGA384_50) == 1);
  CHECK(emulatorVideoMode("mspx", "0.1.alpha", V_CRT384) == 2 && emulatorVideoMode("amiga", "1", 0) == -1);

  // values of the options screen
  {
    Config o;
    o.load();
    o.autoboot = 10;
    o.scanSeconds = 7;
    o.centerX = -5;
    o.centerY = 12;
    o.updatePrereleases = true;
    CHECK(o.save());
    Config o2;
    o2.load();
    CHECK(o2.autoboot == 10 && o2.scanSeconds == 7 && o2.centerX == -5 && o2.centerY == 12 && o2.updatePrereleases);
  }

  // network names and passwords keep ; and #
  write(SD_ROOT "/loader.ini", "wifi_ssid=Casa;Wifi \nwifi_password=p#a;s=s\nwifi_mode=AP\nhostname=zx\nkeyboard=es\n");
  Config w;
  w.load();
  CHECK(w.wifiSsid == "Casa;Wifi " && w.wifiPassword == "p#a;s=s" && w.wifiAccessPoint && w.hostname == "zx" &&
        w.keyboard == "es");
  w.wifiPassword = "new;pass#1";
  w.wifiAccessPoint = false;
  CHECK(w.save());
  Config w2;
  w2.load();
  CHECK(w2.wifiPassword == "new;pass#1" && !w2.wifiAccessPoint && w2.wifiSsid == "Casa;Wifi ");

  // the reference file is larger than 4 KB: keys at its end must survive a save
  {
    std::string ref = read("tools/loader.ini.example");
    CHECK(ref.size() > 4096);
    write(SD_ROOT "/loader.ini", ref);
    Config r;
    r.load();
    CHECK(!r.log);
    r.log = true;
    CHECK(r.save());
    Config r2;
    r2.load();
    CHECK(r2.log && r2.sdKHz == 19000);
    CHECK(read(SD_ROOT "/loader.ini").size() >= ref.size());  // nothing lost
  }
  write(SD_ROOT "/loader.ini",
        "filter=Release\ndefault = cpcesp/CPCESP 0.84.1 alpha ; fixed\ncenter_x=-99\ncenter_y=5\n");
  Config g;
  g.load();
  CHECK(g.filter == FILTER_RELEASE && g.defaultBoot == "cpcesp/CPCESP 0.84.1 alpha");
  CHECK(g.centerX == -16 && g.centerY == 5);
  g.filter = FILTER_RC;
  CHECK(g.save());
  text = read(SD_ROOT "/loader.ini");
  CHECK(text.find("filter=rc") != std::string::npos);
  CHECK(text.find("default = cpcesp/CPCESP 0.84.1 alpha ; fixed") != std::string::npos);
}

static void testMenu() {
  std::vector<Emulator> list = scanCatalog();  // the files created by testCatalog
  Emulator const & zx = list[0];
  Emulator const & msx = list[2];

  CHECK(visibleVersions(zx, FILTER_ALL, "", "").size() == zx.versions.size());
  std::vector<int> stable = visibleVersions(zx, FILTER_RELEASE, "", "");
  CHECK(stable.size() == 5 && zx.versions[stable[0]].version == "1.4.11");
  CHECK(visibleVersions(zx, FILTER_RELEASE, zx.versions[0].id, "").size() == 6);  // the loaded one stays
  CHECK(visibleVersions(msx, FILTER_RELEASE, "", "").size() == 1);                // only the test file 0.0.1
  CHECK(visibleVersions(msx, FILTER_RC, "", "").empty());                         // nothing of that kind: nothing shown
  CHECK(visibleVersions(msx, FILTER_RC, msx.versions[0].id, "").size() == 1);     // but the loaded one
  CHECK(visibleVersions(msx, FILTER_ALPHA, "", "").size() == msx.versions.size() - 1);  // 0.0.1 is a release
  std::vector<int> rc = visibleVersions(zx, FILTER_RC, "", "");
  CHECK(rc.size() == 11 && zx.versions[rc[0]].version == "1.5.rc6" &&
        zx.versions[rc.back()].version == "1.0rc1.villena");
  CHECK(visibleVersions(zx, FILTER_PRERELEASE, "", "").size() == 11 &&
        visibleVersions(zx, FILTER_BETA, "", "").size() == 8);
  CHECK(zx.versions[0].stage == STAGE_RC && list[1].versions[0].stage == STAGE_PRERELEASE);

  std::vector<int> v = { 2, 5, 9 };
  CHECK(snapVersion(v, 5) == 5 && snapVersion(v, 3) == 5 && snapVersion(v, 0) == 2 && snapVersion(v, 20) == 9);
  CHECK(stepVersion(v, 9, 1, true) == 2 && stepVersion(v, 2, -1, true) == 9);
  CHECK(stepVersion(v, 5, 10, false) == 9 && stepVersion(v, 5, -10, false) == 2);

  int e = -1, n = -1;
  CHECK(findVersion(list, "CPCESP", e, n) && e == 1 && n == -1);
  CHECK(findVersion(list, "espectrum/1.4.11", e, n) && e == 0 && zx.versions[n].version == "1.4.11");
  CHECK(findVersion(list, "espectrum/espectrum.1.2", e, n) && zx.versions[n].version == "1.2");
  CHECK(!findVersion(list, "espectrum/9.9", e, n) && !findVersion(list, "amiga", e, n));

  CHECK(rememberedVersion(zx) == -1);
  rememberVersion(zx.versions[7].id);
  CHECK(rememberedVersion(zx) == 7 && rememberedVersion(msx) == -1);

  isCompatible(msx.versions.front());
  isCompatible(msx.versions.back());
  saveCompatCache(list);
  std::vector<Emulator> again = scanCatalog();
  CHECK(again[2].versions.back().compat == 0 && again[2].versions.front().compat == 1);
}

static SaveResult save(std::string const & path, std::string const & data, bool keep = true) {
  return storeSave(
      path, data.size(),
      [&](uint32_t o, uint8_t * d, uint32_t n) {
        memcpy(d, data.data() + o, n);
        return true;
      },
      keep, [](int) {});
}

static void testStore() {
  CHECK(crc32Update(0, "123456789", 9) == 0xCBF43926u);

  std::string p = SD_ROOT "/nvs.bin", chosen;
  std::string one(10000, 'a'), two(10000, 'b'), three(10000, 'c');
  Sum sum;
  CHECK(storeFind(p, 10000, chosen, sum) == FOUND_NONE);
  CHECK(save(p, one) == SAVE_OK);
  CHECK(storeFind(p, 10000, chosen, sum) == FOUND_CURRENT && read(chosen) == one);
  CHECK(save(p, two) == SAVE_OK);
  CHECK(read(p) == two && read(p + ".prev") == one);
  CHECK(save(p, two) == SAVE_UNCHANGED);  // unchanged: nothing written, the previous copy stays
  CHECK(read(p + ".prev") == one);

  std::string bad = two;
  bad[5000] = 'z';
  write(p, bad);  // corrupted on the card
  CHECK(storeFind(p, 10000, chosen, sum) == FOUND_PREVIOUS && read(chosen) == one);
  CHECK(save(p, two) == SAVE_OK && read(p) == two);  // same data, damaged file: written again
  CHECK(read(p + ".prev") == one);
  write(p, bad);
  CHECK(save(p, three) == SAVE_OK);  // the damaged copy must not replace the good one
  CHECK(read(p) == three && read(p + ".prev") == one);

  write(p, "short");
  write(p + ".prev", bad);
  CHECK(storeFind(p, 10000, chosen, sum) == FOUND_DAMAGED);

  remove(p.c_str());  // interrupted rotation: only the previous copy
  CHECK(save(p, one) == SAVE_OK && save(p, two) == SAVE_OK);
  remove(p.c_str());
  CHECK(storeFind(p, 10000, chosen, sum) == FOUND_PREVIOUS && read(chosen) == one);

  // a copy written by loader 0.0.1 has no .crc
  std::string q = SD_ROOT "/old.bin";
  write(q, one);
  CHECK(storeFind(q, 10000, chosen, sum) == FOUND_CURRENT);
  CHECK(storeFind(q, 20000, chosen, sum) == FOUND_DAMAGED);
  CHECK(save(q, two) == SAVE_OK && read(q + ".prev") == one);
  CHECK(storeFind(q + ".prev", 10000, chosen, sum) == FOUND_CURRENT && exists(q + ".prev.crc"));

  // a failing source leaves the existing copy alone
  CHECK(
      storeSave(q, 10000, [](uint32_t, uint8_t *, uint32_t) { return false; }, true, [](int) {}) == SAVE_SOURCE_ERROR);
  CHECK(read(q) == two && !exists(q + ".tmp"));
  CHECK(save(SD_ROOT "/missing/x.bin", one) == SAVE_WRITE_ERROR);
}

// Simulated NOR flash: erase sets 0xFF, write can only clear bits
struct FakeFlash {
  std::string data;
  int erases = 0, blockErases = 0, writes = 0;
  bool bad = false;
  explicit FakeFlash(size_t size) : data(size, (char)0xFF) {}
  FlashIo io() {
    return {
      (uint32_t)data.size(),
      [this](uint32_t o, void * d, uint32_t n) {
        memcpy(d, data.data() + o, n);
        return true;
      },
      [this](uint32_t o, uint32_t n) {
        if (o % 4096 || n % 4096) bad = true;
        memset(&data[o], 0xFF, n);
        ++erases;
        if (n == 65536) ++blockErases;
        return true;
      },
      [this](uint32_t o, const void * d, uint32_t n) {
        for (uint32_t i = 0; i < n; ++i) data[o + i] &= ((const char *)d)[i];
        ++writes;
        return true;
      },
    };
  }
};

static SyncResult sync(FakeFlash & f, std::string const & src, SyncStats & st) {
  st = SyncStats();
  return flashSync(
      f.io(), src.size(),
      [&](uint32_t o, uint8_t * d, uint32_t n) {
        memcpy(d, src.data() + o, n);
        return true;
      },
      [](int) {}, st);
}

static void testFlashSync() {
  const size_t SIZE = 256 * 1024;
  std::string a(200000, 0), b;
  for (size_t i = 0; i < a.size(); ++i) a[i] = (char)(i * 7 + i / 4096);
  FakeFlash f(SIZE);
  SyncStats st;
  f.data.replace(0, 1000, 1000, 'q');  // dirty flash
  CHECK(sync(f, a, st) == SYNC_OK && f.data.compare(0, a.size(), a) == 0);

  int writes = f.writes, erases = f.erases;
  CHECK(sync(f, a, st) == SYNC_OK && st.same == 49 && st.written == 0);
  CHECK(f.writes == writes && f.erases == erases);  // identical: untouched

  b = a;
  b[70000] ^= 0x55;  // one byte in one sector
  CHECK(sync(f, b, st) == SYNC_OK && f.data.compare(0, b.size(), b) == 0);
  CHECK(st.written == 1 && st.blocksErased == 0 && st.sectorsErased <= 1);

  b = a;
  for (size_t i = 65536; i < 65536 * 2; ++i) b[i] = ~b[i];  // a whole block differs
  CHECK(sync(f, b, st) == SYNC_OK && f.data.compare(0, b.size(), b) == 0);
  CHECK(st.blocksErased == 1 && st.sectorsErased == 0);

  std::string empty(SIZE, (char)0xFF), nvs = empty;  // settings: mostly erased
  nvs.replace(0, 3000, 3000, 'n');
  FakeFlash g(SIZE);
  g.data = a + std::string(SIZE - a.size(), 'x');
  writes = g.writes;
  CHECK(sync(g, nvs, st) == SYNC_OK && g.data == nvs);
  CHECK(g.writes - writes == 1);  // only the sector with data is written
  CHECK(sync(g, empty, st) == SYNC_OK && g.data == empty);
  CHECK(!f.bad && !g.bad);

  CHECK(flashSync(
            f.io(), 1000, [](uint32_t, uint8_t *, uint32_t) { return false; }, [](int) {}, st) == SYNC_SOURCE_ERROR);
  CHECK(flashSync(
            f.io(), SIZE + 1, [](uint32_t, uint8_t *, uint32_t) { return true; }, [](int) {}, st) == SYNC_FLASH_ERROR);
}

static void hex(const uint8_t * d, char * out) {
  for (int i = 0; i < 32; ++i) sprintf(out + i * 2, "%02x", d[i]);
}

static void testFingerprint() {
  uint8_t d[32];
  char h[65];
  Sha256 a;
  a.update("abc", 3);
  a.final(d);
  hex(d, h);
  CHECK(std::string(h) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
  Sha256 b;
  std::string m(1000000, 'a');
  for (size_t i = 0; i < m.size(); i += 777) b.update(m.data() + i, std::min<size_t>(777, m.size() - i));
  b.final(d);
  hex(d, h);
  CHECK(std::string(h) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");

  // CPCESP 1.0 from the database, by its digest
  uint8_t cpc[32];
  const char * x = "cd20f7a06d38189fc9be879b51c40712ca25e1d508fb31348deae5a5e6bda3f8";
  for (int i = 0; i < 32; ++i) {
    unsigned v;
    sscanf(x + i * 2, "%2x", &v);
    cpc[i] = v;
  }
  CHECK(dbFind(cpc) && std::string(dbFind(cpc)->version) == "1.0" && dbFind(cpc)->official);
  Version v = { "cpcesp/copy", "copy", "", STAGE_RELEASE, -1, CHECK_PENDING, nullptr };
  CHECK(classify(v, cpc));
  CHECK(v.check == CHECK_OFFICIAL && v.shown() == "1.0");
  // what it needs and its partition layout come with it: the file is not read for them
  CHECK(v.compat == COMPAT_OK && (v.features & FEATURE_NEEDS_PSRAM) && (v.features & FEATURE_MCP_KEYBOARD));
  Version w = { "mspx/copy", "copy", "", STAGE_RELEASE, -1, CHECK_PENDING, nullptr };
  // a version found on GitHub, before it is downloaded: what the database says of it for a board
  // a board: PSRAM in KB, and an ESPectrum+ (which has a membrane)
  auto board = [](int psramKB, bool espectrumPlus, bool zxBoard = false) {
    HostBoard b;
    b.psramKB = psramKB;
    b.espectrumPlus = espectrumPlus;
    b.zxBoard = zxBoard || espectrumPlus;
    return b;
  };
  CHECK(versionFit("espectrum", "1.5", board(4096, true)) == FIT_OK &&
        versionFit("espectrum", "9.9", board(4096, false)) == FIT_UNKNOWN);
  // ESP-IDF stops 1.5 without PSRAM ("needed for external .bss segment"), not 1.4.15
  CHECK(versionFit("espectrum", "1.5", board(0, false)) == FIT_NO_PSRAM &&
        versionFit("mspx", "0.1", board(0, false)) == FIT_NO_PSRAM &&
        versionFit("espectrum", "1.4.15", board(0, false)) == FIT_OK);
  CHECK(versionFit("cpcesp", "1.0", board(0, false)) == FIT_NO_PSRAM &&
        versionFit("cpcesp", "1.0", board(4096, false)) == FIT_OK);
  CHECK(versionFit("espectrum", "1.4.15", board(4096, true)) == FIT_NO_KEYBOARD &&
        versionFit("espectrum", "1.4.15", board(4096, false)) == FIT_OK);
  CHECK(versionFit("espectrum", "1.0beta1", board(4096, false)) == FIT_OLD_LAYOUT &&
        versionFit("espectrum", "1.0", board(4096, false)) == FIT_OK);  // 1.0 keeps the partition and does not use it
  CHECK(versionFit("cpcesp", "0.84.1", board(4096, false)) == FIT_OK);
  // MSPX does not read the ZX keyboard of any board, ESPectrum the membrane of an ESPectrum board
  CHECK(versionFit("mspx", "0.1", board(4096, true)) == FIT_NO_KEYBOARD &&
        versionFit("mspx", "0.1", board(4096, false, true)) == FIT_NO_KEYBOARD &&
        versionFit("mspx", "0.1", board(4096, false)) == FIT_OK);
  CHECK(versionFit("espectrum", "1.4.15", board(4096, false, true)) == FIT_OK);  // "0.84.1 alpha" in the database
  CHECK(!classify(w, cpc));                                                      // right file, wrong folder
  CHECK(w.check == CHECK_MISMATCH && !w.dbVersion && w.compat < 0);
  Version named = { "cpcesp/CPCESP.0.85", "0.85", "", STAGE_RELEASE, -1, CHECK_PENDING, nullptr };
  classify(named, d);  // name of a known version, other contents
  CHECK(named.check == CHECK_MISMATCH && named.shown() == "0.85");
  // the update file of ESPectrum 1.4.15 on GitHub, named firmware.upg: version and origin from the database
  const uint8_t upg[32] = { 0xa9, 0xf5, 0x63, 0x3c, 0x63, 0x51, 0xa7, 0xa5, 0x71, 0xe6, 0x41,
                            0x1f, 0x22, 0xe5, 0xd7, 0x2b, 0x42, 0xbf, 0x1a, 0xf7, 0xd5, 0xbe,
                            0x89, 0x87, 0x3c, 0x53, 0xd0, 0x0b, 0x59, 0x1a, 0x83, 0xe8 };
  Version app = { "espectrum/firmware", "firmware", "", STAGE_RELEASE, -1, CHECK_PENDING, nullptr };
  classify(app, upg);
  CHECK(app.check == CHECK_OFFICIAL && app.shown() == "1.4.15" && app.origin == ORIGIN_GITHUB);
  const uint8_t rc6[32] = {
    0x2a, 0x42, 0xcf, 0x5d, 0x02, 0xa1, 0x5f, 0xa7, 0x0a, 0x64, 0xd5, 0x40, 0xb3, 0x8f, 0x51, 0x12,
    0x07, 0x61, 0xdd, 0x5a, 0x68, 0xfb, 0x2f, 0x8b, 0x7c, 0xc6, 0x53, 0x9b, 0x84, 0x8b, 0x16, 0x20
  };  // ESPectrum 1.5.rc6, sent privately to the beta testers
  classify(app, rc6);
  CHECK(app.shown() == "1.5.rc6" && app.origin == ORIGIN_PRIVATE);
  CHECK(app.stage == STAGE_RC);  // the kind comes from the database too, not from the name "firmware"
  Version other = { "cpcesp/mine", "9.9", "", STAGE_RELEASE, -1, CHECK_PENDING, nullptr };
  classify(other, d);
  CHECK(other.check == CHECK_UNKNOWN);

  // the worker finishes the files and the cache restores the result
  std::vector<Emulator> list = scanCatalog();
  FingerprintWorker fw;
  int steps = 0;
  while (!fw.idle(list) && steps < 10000) {
    fw.step(list, nullptr, 3);
    ++steps;
  }
  CHECK(fw.idle(list));
  // the test files carry real version names with other contents
  for (auto const & e : list)
    for (auto const & v : e.versions)
      CHECK(v.check == (v.version == "0.0.1" || v.version == "1.4pr3" ? CHECK_UNKNOWN : CHECK_MISMATCH));
  write(list[1].versions[0].path, std::string("changed"));
  std::vector<Emulator> again = scanCatalog();
  loadFingerprints(again);
  CHECK(again[1].versions[0].check == CHECK_PENDING && again[1].versions[1].check == CHECK_MISMATCH);
  CHECK(again[1].versions[1].features == 0);  // restored from the cache too

  // the digest the worker keeps is the one of the file, also when it is read in several steps
  std::string abcPath = SD_ROOT "/.loader/firmwares/mspx/MSPX.8.0.alpha.bin";
  write(abcPath, "abc");
  std::vector<Emulator> withAbc = scanCatalog();
  FingerprintWorker digester;
  for (int i = 0; i < 10000 && !digester.idle(withAbc); ++i) digester.step(withAbc, nullptr, 2);
  CHECK(
      read(CACHE_DIR "/fingerprints.cache").find("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") !=
      std::string::npos);
  remove(abcPath.c_str());

  // what an image needs, found in its text even across two pieces of the read
  std::string dir = SD_ROOT "/.loader/firmwares/mspx";
  std::string image(10000, 'x');
  image.replace(4096 - 4, 8, "MCP23017");  // split over the first 4 KB piece
  image.replace(7000, 28, "Failed to init external RAM!");
  write(dir + "/MSPX.9.0.alpha.bin", image);
  write(dir + "/MSPX.9.1.alpha.bin", std::string(5000, 'y'));
  std::vector<Emulator> scanned = scanCatalog();
  FingerprintWorker worker;
  for (int n = 0; !worker.idle(scanned) && n < 10000; ++n) worker.step(scanned, nullptr, 4096);
  Version const *needs = nullptr, *plain = nullptr;
  for (auto const & v : scanned[2].versions) {
    if (v.version == "9.0.alpha") needs = &v;
    if (v.version == "9.1.alpha") plain = &v;
  }
  CHECK(needs && plain && needs->features == (FEATURE_NEEDS_PSRAM | FEATURE_MCP_KEYBOARD) && plain->features == 0);
  // Bluetooth in an image: Bluepad32, and the joystick slots of ESPectrum 1.5
  write(dir + "/MSPX.9.2.alpha.bin",
        std::string(3000, 'z') + "Bluepad32 (C) 2016" + std::string(3000, 'z') + "btGP1MAC");
  write(dir + "/MSPX.9.3.alpha.bin", std::string(3000, 'z') + "Bluepad32" + std::string(100, 'z'));
  write(dir + "/MSPX.9.4.alpha.bin", std::string(3000, 'z') + "Kbd / DB9 adapter" + std::string(100, 'z'));
  write(dir + "/MSPX.9.5.alpha.bin", std::string(3000, 'z') + "rst_button" + std::string(100, 'z'));
  std::vector<Emulator> bt = scanCatalog();
  FingerprintWorker btWorker;
  for (int n = 0; !btWorker.idle(bt) && n < 10000; ++n) btWorker.step(bt, nullptr, 4096);
  int slots = -1, keys = -1, db9 = -1;
  for (auto const & v : bt[2].versions) {
    if (v.version == "9.2.alpha") slots = v.features;
    if (v.version == "9.3.alpha") keys = v.features;
    if (v.version == "9.4.alpha") db9 = v.features;
    if (v.version == "9.5.alpha") CHECK(v.features == FEATURE_RST_BUTTON);  // the hardware reset button setting
  }
  CHECK(db9 == FEATURE_DB9_ADAPTER);  // the DB9 adapter as second PS/2 device: CPCESP 1.0.rc2 on, MSPX 0.1
  CHECK(slots == (FEATURE_BLUETOOTH | FEATURE_BT_SLOTS) && keys == FEATURE_BLUETOOTH);
  CHECK(btShareWith("mspx", slots) == BT_SHARE_SLOTS && btShareWith("cpcesp", keys) == BT_SHARE_KEYS);
  CHECK(btShareWith("espectrum", 0) == BT_SHARE_NONE && btShareWith("cpcesp", FEATURE_NEEDS_PSRAM) == BT_SHARE_NONE);
  CHECK(btShareWith("espectrum", -1) == BT_SHARE_SLOTS && btShareWith("cpcesp", -1) == BT_SHARE_NONE);  // not read yet
  remove((dir + "/MSPX.9.2.alpha.bin").c_str());
  remove((dir + "/MSPX.9.3.alpha.bin").c_str());
  remove((dir + "/MSPX.9.4.alpha.bin").c_str());
  remove((dir + "/MSPX.9.5.alpha.bin").c_str());
  hostBoard = HostBoard();
  CHECK(problem(*needs) == PROBLEM_NONE && problem(*plain) == PROBLEM_NONE);  // board not known
  hostBoard.psramKB = 0;
  CHECK(problem(*needs) == PROBLEM_PSRAM && !bootable(*needs) && problem(*plain) == PROBLEM_NONE);
  Version cpc84{}, mspx{};  // CPCESP needs PSRAM by the emulator, read or not
  cpc84.id = "cpcesp/CPCESP 0.84";
  cpc84.version = "0.84";
  cpc84.compat = 1;
  cpc84.features = -1;
  mspx = cpc84;
  mspx.id = "mspx/MSPX.0.1.alpha";
  mspx.version = "0.1.alpha";
  CHECK(problem(cpc84) == PROBLEM_PSRAM && problem(mspx) == PROBLEM_NONE);
  cpc84.features = 0;
  cpc84.dbVersion = "1.0";
  CHECK(problem(cpc84) == PROBLEM_PSRAM);
  hostBoard.psramKB = 4096;
  hostBoard.espectrumPlus = hostBoard.zxBoard = true;
  // an ESPectrum+: the images that read its keyboard (the text of the MCP23017), as ESPectrum images
  Version mcp = *needs, noMcp = *plain;
  mcp.id = "espectrum/ESPectrum.9.0";
  noMcp.id = "espectrum/ESPectrum.9.1";
  CHECK(problem(mcp) == PROBLEM_NONE && problem(noMcp) == PROBLEM_KEYBOARD && bootable(noMcp));
  // MSPX reads no ZX keyboard, its text of the MCP23017 included; with another keyboard, no warning
  CHECK(problem(*needs) == PROBLEM_KEYBOARD && problem(mspx) == PROBLEM_KEYBOARD && bootable(*needs));
  hostBoard.otherKeyboard = true;
  CHECK(problem(*needs) == PROBLEM_NONE && problem(noMcp) == PROBLEM_NONE);
  // an ESPectrum: the membrane is read by all but MSPX
  hostBoard.espectrumPlus = hostBoard.otherKeyboard = false;
  CHECK(problem(noMcp) == PROBLEM_NONE && problem(*plain) == PROBLEM_KEYBOARD);
  hostBoard = HostBoard();
  remove((dir + "/MSPX.9.0.alpha.bin").c_str());
  remove((dir + "/MSPX.9.1.alpha.bin").c_str());
}

static void testZip() {
  std::string dir = ZIPS, data = read(dir + "/image.bin"), other = read(dir + "/other.bin");
  std::vector<ZipEntry> entries;
  CHECK(!zipEntries(dir + "/broken.zip", entries) && !zipEntries(dir + "/missing.zip", entries));
  CHECK(zipEntries(dir + "/deflated.zip", entries) && entries.size() == 3);
  CHECK(entries[1].name == "1.0/MSPX.0.30.alpha.bin" && entries[1].method == 8 && zipSupported(entries[1]));
  CHECK(zipEntries(dir + "/encrypted.zip", entries) && entries.size() == 1 && !zipSupported(entries[0]));

  // the same bytes as the original, read in order, skipping ahead and going back
  for (const char * zip : { "stored.zip", "deflated.zip" }) {
    BinFile f;
    std::string entry = std::string(zip) == "stored.zip" ? "image.bin" : "1.0/MSPX.0.30.alpha.bin";
    CHECK(f.open(dir + "/" + zip, entry) && f.size() == data.size());
    std::string got(data.size(), '\0');
    bool ok = true;
    for (uint32_t o = 0; o < data.size(); o += 4096) {
      uint32_t n = std::min<uint32_t>(4096, data.size() - o);
      ok = ok && f.read(o, &got[o], n);
    }
    CHECK(ok && got == data);
    char a[100], b[100];
    CHECK(f.read(250000, a, 100) && !memcmp(a, data.data() + 250000, 100));
    CHECK(f.read(0x8000, b, 100) && !memcmp(b, data.data() + 0x8000, 100));  // back
    CHECK(f.read(299990, a, 10) && !memcmp(a, data.data() + 299990, 10));    // the end
    CHECK(!f.read(299995, a, 10) && !f.read(400000, a, 1));                  // past it
  }
  BinFile g;
  CHECK(g.open(dir + "/deflated.zip", "MSPX.0.31.alpha.bin") && g.size() == other.size());
  std::string got(other.size(), '\0');
  CHECK(g.read(0, &got[0], other.size()) && got == other);
  CHECK(!g.open(dir + "/deflated.zip", "nothing.bin") && !g.open(dir + "/encrypted.zip", "image.bin"));
  BinFile plain;
  CHECK(plain.open(dir + "/image.bin") && plain.size() == data.size() && plain.read(1000, &got[0], 50) &&
        !memcmp(got.data(), data.data() + 1000, 50));

  // flash written straight from a compressed entry
  FakeFlash flash(512 * 1024);
  SyncStats st;
  BinFile src;
  CHECK(src.open(dir + "/deflated.zip", "1.0/MSPX.0.30.alpha.bin"));
  CHECK(flashSync(
            flash.io(), data.size(), [&](uint32_t o, uint8_t * d, uint32_t n) { return src.read(o, d, n); }, [](int) {},
            st) == SYNC_OK);
  CHECK(flash.data.compare(0, data.size(), data) == 0);

  // in the catalogue each .bin of a zip is a version, named after the .bin
  std::string mspx = SD_ROOT "/.loader/firmwares/mspx/";
  write(mspx + "pack.zip", read(dir + "/deflated.zip"));
  write(mspx + "locked.zip", read(dir + "/encrypted.zip"));
  std::vector<Emulator> list = scanCatalog();
  Emulator const & m = list[2];
  int found = 0;
  for (auto const & v : m.versions) {
    if (v.version == "0.31.alpha") {
      ++found;
      CHECK(v.entry == "MSPX.0.31.alpha.bin" && v.id == "mspx/MSPX.0.31.alpha");
    }
    if (v.version == "0.30.alpha") {
      ++found;
      CHECK(v.entry == "1.0/MSPX.0.30.alpha.bin" && isCompatible(v));
    }
    if (v.id == "mspx/image") {
      ++found;
      CHECK(v.compat == COMPAT_UNREADABLE && !isCompatible(v) && layoutBlocked(v));
    }  // encrypted: listed, not usable
  }
  CHECK(found == 3 && m.versions[0].version == "0.31.alpha");
  remove((mspx + "pack.zip").c_str());
  remove((mspx + "locked.zip").c_str());
}

// The explorer of the card on the page
static void testSdExplorer() {
  const std::string S = SD_ROOT;
  CHECK(sdPath("", false) == S && sdPath("", true).empty());  // the root is read, never written as such
  CHECK(sdPath("games/Spectrum/x.tap", true) == S + "/games/Spectrum/x.tap");
  CHECK(sdPath(".p/x.tzx", true) == S + "/.p/x.tzx");  // hidden folders of the emulators are fine
  CHECK(sdPath(".loader/firmwares/espectrum/a.bin", false) == S + "/.loader/firmwares/espectrum/a.bin");
  CHECK(sdPath(".loader/x", true).empty() && sdPath(".LOADER", true).empty());  // the files of the loader: read only
  CHECK(sdPath("../x", false).empty() && sdPath("a/../b", false).empty() && sdPath("a//b", false).empty());
  CHECK(sdPath("a/b:c", true).empty() && sdPath("a/x" UPLOAD_SUFFIX, true).empty() && sdPath("a/b ", true).empty());
  CHECK(sdPath("1/2/3/4/5/6/7/8/9/10", true) == S + "/1/2/3/4/5/6/7/8/9/10" &&
        sdPath("1/2/3/4/5/6/7/8/9/10/11", true).empty());
  // folders made, listed folders first, removed with what they hold
  std::string game = sdPath("Games/Spectrum/Manic Miner.tap", true);
  CHECK(sdMakeParents(game));
  write(game, "x");
  write(S + "/Games/Spectrum/a.tzx", "yy");
  write(S + "/Games/Spectrum/half" UPLOAD_SUFFIX, "z");
  mkdir((S + "/Games/Spectrum/Zeta").c_str(), 0777);
  std::vector<SdEntry> in;
  CHECK(sdList(S + "/Games/Spectrum", in) && in.size() == 3);
  CHECK(in[0].dir && in[0].name == "Zeta" && in[1].name == "a.tzx" && in[1].size == 2 &&
        in[2].name == "Manic Miner.tap");
  std::vector<SdEntry> none;
  CHECK(!sdList(S + "/nowhere", none));
  CHECK(sdRemove(S + "/Games"));
  struct stat st;
  CHECK(stat((S + "/Games").c_str(), &st) != 0);
  CHECK(!sdRemove(S + "/Games"));
}

static void testFiles() {
  const std::string F = SD_ROOT "/.loader/firmwares";
  CHECK(firmwarePath("espectrum/a.bin", true) == F + "/espectrum/a.bin");
  CHECK(firmwarePath("mspx/a/b/c/x.ZIP", true) == F + "/mspx/a/b/c/x.ZIP");
  CHECK(firmwarePath("mspx/a/b/c/d/x.bin", true).empty());  // 4 folders
  CHECK(firmwarePath("other/x.bin", true).empty());
  CHECK(firmwarePath("espectrum/../x.bin", true).empty());
  CHECK(firmwarePath("espectrum/.x.bin", true).empty());
  CHECK(firmwarePath("espectrum//x.bin", true).empty());
  CHECK(firmwarePath("espectrum/x.txt", true).empty());
  CHECK(firmwarePath("espectrum/x.txt", false) == F + "/espectrum/x.txt");
  CHECK(firmwarePath("espectrum/a:b.bin", true).empty());
  CHECK(firmwarePath("espectrum/x.bin" UPLOAD_SUFFIX, false).empty());
  CHECK(firmwarePath("espectrum", false).empty());

  std::string p = firmwarePath("cpcesp/new/deep/x.bin", true);
  CHECK(makeParents(p));
  write(p, std::string("\xE9\x04\x02\x20", 4) + std::string(300, 'x'));
  CHECK(checkContent(p, "x.bin") == CONTENT_OK);
  write(p + UPLOAD_SUFFIX, "partial");
  std::vector<FileInfo> l = listFirmwares("cpcesp");
  bool seen = false, partial = false;
  for (auto const & i : l) {
    seen |= i.path == "cpcesp/new/deep/x.bin" && i.size == 304;
    partial |= i.path.find(UPLOAD_SUFFIX) != std::string::npos;
  }
  CHECK(seen && !partial);
  removePartial("cpcesp");
  CHECK(!exists(p + UPLOAD_SUFFIX));
  CHECK(remove(p.c_str()) == 0);
  removeEmptyParents(p);
  CHECK(!exists(F + "/cpcesp/new") && exists(F + "/cpcesp"));

  std::string bad = F + "/mspx/bad.bin";
  write(bad, "hello");
  CHECK(checkContent(bad, "bad.bin") == CONTENT_NOT_FIRMWARE);
  std::string merged(0x9000, '\xFF');
  merged[0x1000] = '\xE9';
  merged[0x8000] = '\xAA';
  merged[0x8001] = '\x50';
  write(bad, merged);
  CHECK(checkContent(bad, "bad.bin") == CONTENT_OK);
  remove(bad.c_str());
  CHECK(checkContent(ZIPS "/deflated.zip", "deflated.zip") == CONTENT_OK);
  CHECK(checkContent(ZIPS "/broken.zip", "broken.zip") == CONTENT_NOT_FIRMWARE);
  CHECK(checkContent(ZIPS "/encrypted.zip", "e.zip") == CONTENT_NO_BIN_IN_ZIP);

  // a small app image: header, two segments, padding with the checksum, digest
  std::string app(24, 0);
  app[0] = (char)0xE9;
  app[1] = 2;
  app[23] = 1;
  std::string desc(256, 0);
  desc[0] = 0x32;
  desc[1] = 0x54;
  desc[2] = (char)0xCD;
  desc[3] = (char)0xAB;
  memcpy(&desc[16], "1.2.3", 5);
  memcpy(&desc[48], "loader-network", 14);
  auto segment = [](std::string const & data) {
    uint32_t h[2] = { 0x3f400020, (uint32_t)data.size() };
    return std::string((char *)h, 8) + data;
  };
  app += segment(desc) + segment(std::string(1000, 'x'));
  app += std::string((app.size() / 16 + 1) * 16 - app.size(), 0);
  Sha256 sh;
  uint8_t dg[32];
  sh.update(app.data(), app.size());
  sh.final(dg);
  std::string image = app + std::string((char *)dg, 32);
  std::string ap = SD_ROOT "/app.bin";
  write(ap, image + std::string(500, (char)0xFF));  // padded, as when read back from flash
  AppInfo ai;
  CHECK(checkApp(ap, ai) && ai.project == "loader-network" && ai.version == "1.2.3" && ai.length == image.size());
  image[300] ^= 1;
  write(ap, image);
  CHECK(!checkApp(ap, ai));
  write(ap, image.substr(0, 600));
  CHECK(!checkApp(ap, ai));
  remove(ap.c_str());

  // one entry of a zip renamed or deleted; the others copied as they are
  {
    std::string src = ZIPS "/deflated.zip", a = SD_ROOT "/a.zip", b = SD_ROOT "/b.zip";
    std::string data = read(ZIPS "/image.bin"), other = read(ZIPS "/other.bin");
    int last = -1;
    CHECK(zipRewrite(src, "MSPX.0.31.alpha.bin", "beta/MSPX.0.32.bin", a, [&](int pc) { last = pc; }) && last == 100);
    std::vector<ZipEntry> z;
    CHECK(zipEntries(a, z) && z.size() == 3 && z[2].name == "beta/MSPX.0.32.bin" && z[0].name == "notes.txt");
    BinFile f;
    std::string got(other.size(), 0);
    CHECK(f.open(a, "beta/MSPX.0.32.bin") && f.size() == other.size() && f.read(0, &got[0], got.size()) &&
          got == other);
    f.close();
    CHECK(zipRewrite(a, "notes.txt", "", b, nullptr));
    CHECK(zipEntries(b, z) && z.size() == 2 && z[0].name == "1.0/MSPX.0.30.alpha.bin");
    got.assign(data.size(), 0);
    CHECK(f.open(b, "1.0/MSPX.0.30.alpha.bin") && f.read(0, &got[0], got.size()) && got == data);
    f.close();
    CHECK(!zipRewrite(b, "missing.bin", "", a, nullptr));
    CHECK(!zipRewrite(b, "1.0/MSPX.0.30.alpha.bin", "beta/MSPX.0.32.bin", a, nullptr));  // name taken
    CHECK(!zipRewrite(ZIPS "/broken.zip", "x", "", a, nullptr));
    CHECK(zipEntries(ZIPS "/comment.zip", z) && z.size() == 1 && z[0].name == "a/MSPX.0.40.alpha.bin");
    CHECK(zipRewrite(ZIPS "/comment.zip", "a/MSPX.0.40.alpha.bin", "b.bin", a, nullptr) && zipEntries(a, z) &&
          z.size() == 1 && z[0].name == "b.bin" &&
          read(a).substr(read(a).size() - 3000) ==
              read(ZIPS "/comment.zip").substr(read(ZIPS "/comment.zip").size() - 3000));
    CHECK(zipRewrite(ZIPS "/stored.zip", "image.bin", "", a, nullptr) && zipEntries(a, z) && z.empty());
    remove(a.c_str());
    remove(b.c_str());
    CHECK(zipEntryName("a/b.bin") && !zipEntryName("../b.bin") && !zipEntryName("/b.bin") &&
          !zipEntryName("a//b.bin") && !zipEntryName("a\\b.bin") && !zipEntryName(""));
  }
  CHECK(decimal(0) == "0" && decimal(7948206080LL) == "7948206080" && decimal(-1735000000) == "-1735000000");
  CHECK(urlDecode("a%20b+c%2Fd%zz") == "a b c/d%zz");
  CHECK(jsonString("a\"b\\c\n") == "\"a\\\"b\\\\c\\u000a\"");
}

static void testReleases() {
  // the parts of a GitHub answer that matter, with others around that use the same keys
  std::string json = R"([
    {"url":"https://api.github.com/x","tag_name":"v1.5.0-rc1","name":"ignored \"quoted\" \u00e9",
     "author":{"name":"someone","size":3},"draft":false,"prerelease":true,"published_at":"2026-03-01T11:30:05Z",
     "assets":[{"url":"u","name":"ESPectrum.1.5.0.bin","uploader":{"name":"bot"},"size":1878064,
                "digest":"sha256:2a42cf5d","browser_download_url":"https://github.com/o/r/releases/download/v1.5.0-rc1/ESPectrum.1.5.0.bin"},
               {"name":"firmware.upg","size":12,"digest":null,"browser_download_url":"https://x/f.upg"}],
     "body":"notes with [brackets] and {braces}, \n escaped"},
    {"tag_name":"0.84.1","prerelease":false,"draft":true,"assets":[]}
  ])";
  for (size_t piece : { (size_t)1, (size_t)7, json.size() }) {
    ReleaseParser p;
    for (size_t i = 0; i < json.size(); i += piece) p.feed(json.data() + i, std::min(piece, json.size() - i));
    CHECK(p.ok() && p.releases.size() == 2);
    if (p.releases.size() != 2) continue;
    Release const & r = p.releases[0];
    CHECK(r.tag == "v1.5.0-rc1" && r.prerelease && !r.draft && r.assets.size() == 2 && r.published == "2026-03-01");
    if (r.assets.size() == 2) {
      CHECK(r.assets[0].name == "ESPectrum.1.5.0.bin" && r.assets[0].size == 1878064 &&
            r.assets[0].sha256 == "2a42cf5d");
      CHECK(r.assets[0].url == "https://github.com/o/r/releases/download/v1.5.0-rc1/ESPectrum.1.5.0.bin");
      CHECK(r.assets[1].name == "firmware.upg" && r.assets[1].sha256.empty());
    }
    CHECK(p.releases[1].tag == "0.84.1" && p.releases[1].draft && p.releases[1].assets.empty());
  }
  ReleaseParser bad;
  bad.feed("{\"message\":\"Not Found\"}", 25);  // an error answer is an object
  CHECK(!bad.ok());
}

static void testOffers() {
  CHECK(compareVersions("v1.4.15", "1.4.11") > 0 && compareVersions("1.2.0-beta1", "1.2.0") < 0);
  // prereleases of a release candidate (Patreon, 2023), builds named by date, and versions such as 1.0.4
  CHECK(compareVersions("1.0rc2.pr1", "1.0rc2") < 0 && compareVersions("1.0rc2.pr3", "1.0rc2.pr1.hotfix1") > 0 &&
        compareVersions("1.0rc2.pr3.hotfix1", "1.0rc2.pr3") > 0 && compareVersions("1.0rc2", "1.0rc3.pr1") < 0 &&
        compareVersions("1.0rc3.pr4", "1.0rc3") < 0);
  CHECK(compareVersions("1.0pr1.231027", "1.0pr1") > 0 && compareVersions("1.0pr1.231212.2", "1.0pr1.231212") > 0 &&
        compareVersions("1.0.0.240112", "1.0") > 0 && compareVersions("1.0.0.240112", "1.0.4") < 0 &&
        compareVersions("1.0.7", "1.1") < 0 && compareVersions("1.4.pr6.11", "1.4.pr6") > 0 &&
        compareVersions("1.4.pr6.12", "1.4.pr6.11") > 0);
  CHECK(compareVersions("1.2.0-beta2", "1.2.0-beta1") > 0 && compareVersions("v1.1.0", "1.1.0") == 0);
  CHECK(versionOfAsset("ESPectrum.1.4.15.bin", "espectrum") == "1.4.15" &&
        versionOfAsset("CPCESP-1.0.zip", "cpcesp") == "1.0");
  CHECK(versionOfAsset("other.bin", "cpcesp") == "other" &&
        versionOfAsset("ESPectrum1.0rc1.hotfix1.bin", "espectrum") == "1.0rc1.hotfix1");

  auto release = [](const char * tag, bool pre, std::vector<std::string> names) {
    Release r;
    r.tag = tag;
    r.prerelease = pre;
    for (auto const & n : names) {
      ReleaseAsset a;
      a.name = n;
      a.size = 1;
      a.url = "https://x/" + n;
      r.assets.push_back(a);
    }
    return r;
  };
  Installed have;
  have.loader = "1.4.0";
  have.files[TARGET_ESPECTRUM].insert("espectrum.1.4.11.bin");
  // one file per version, loader-<version>.bin; the files of the versions with two apps (before
  // 1.4.0: loader-update-, network-) and the full image are for another partition table or for USB
  std::vector<Release> mine = {
    release("v1.5.0-beta1", true, { "loader-1.5.0-beta1.bin", "loader-full-1.5.0-beta1.bin", "sd.zip" }),
    release("v1.4.0", false, { "loader-full-1.4.0.bin", "loader-1.4.0.bin" }),
    release("v1.3.1", false, { "loader-full-1.3.1.bin", "loader-update-1.3.1.bin", "network-1.3.1.bin" })
  };
  std::vector<Offer> o = offersOf("bmo00/emu-loader-esp32", TARGET_LOADER, mine, false, have);
  CHECK(o.size() == 1 && o[0].target == TARGET_LOADER && o[0].version == "1.4.0" && o[0].state == OFFER_INSTALLED);
  o = offersOf("bmo00/emu-loader-esp32", TARGET_LOADER, mine, true, have);
  CHECK(o.size() == 2 && o[0].version == "1.5.0-beta1" && o[0].state == OFFER_NEW && o[0].prerelease &&
        o[1].state == OFFER_INSTALLED);
  have.loader = "1.5.0";
  o = offersOf("bmo00/emu-loader-esp32", TARGET_LOADER, mine, true, have);
  CHECK(o.size() == 2 && o[0].state == OFFER_OLDER && o[1].state == OFFER_OLDER);
  std::vector<Release> zx = { release("v1.4.15", false, { "ESPectrum.1.4.15.bin", "firmware.upg", "firmware.bin" }),
                              release("v1.4.11", false, { "ESPectrum.1.4.11.bin", "firmware.upg" }) };
  zx[1].draft = true;
  o = offersOf("EremusOne/ESPectrum", TARGET_ESPECTRUM, zx, false, have);
  CHECK(o.size() == 1 && o[0].version == "1.4.15" && o[0].state == OFFER_NEW && o[0].asset == "ESPectrum.1.4.15.bin");
  CHECK(o.size() == 1 &&
        offerUrl(o[0]) == "https://github.com/EremusOne/ESPectrum/releases/download/v1.4.15/ESPectrum.1.4.15.bin");
  zx[1].draft = false;
  o = offersOf("EremusOne/ESPectrum", TARGET_ESPECTRUM, zx, false, have);
  CHECK(o.size() == 2 && o[1].state == OFFER_ON_CARD);

  // a web installer: the manifest of its Install button (ESP Web Tools)
  WebManifest m;
  const std::string MANIFEST = "https://example.com/firmware/espectrum/manifest.json";
  CHECK(parseManifest("{\n  \"name\": \"ESPectrum\",\n  \"version\": \"1.5\",\n  \"new_install_improv_wait_time\": 0,\n"
                      "  \"builds\": [ { \"chipFamily\": \"ESP32\",\n"
                      "    \"parts\": [ { \"path\": \"ESPectrum-1.5.bin?via=flasher\", \"offset\": 0 } ] } ]\n}",
                      m) &&
        m.name == "ESPectrum" && m.version == "1.5" && m.path == "ESPectrum-1.5.bin?via=flasher" && m.offset == 0);
  CHECK(manifestFileUrl(MANIFEST, m.path) == "https://example.com/firmware/espectrum/ESPectrum-1.5.bin");
  CHECK(manifestFileUrl(MANIFEST, "/bin/a.bin") == "https://example.com/bin/a.bin" &&
        manifestFileUrl(MANIFEST, "https://cdn.example.org/a.bin#x") == "https://cdn.example.org/a.bin" &&
        manifestFileUrl("https://example.com", "a.bin") == "https://example.com/a.bin");
  // several parts: the app; another chip only: nothing; not JSON or no version: nothing
  CHECK(parseManifest("{\"version\":\"v2\",\"builds\":[{\"chipFamily\":\"ESP32-S3\",\"parts\":[{\"path\":\"s3.bin\","
                      "\"offset\":0}]},{\"chipFamily\":\"ESP32\",\"parts\":[{\"path\":\"boot.bin\",\"offset\":4096},"
                      "{\"path\":\"app.bin\",\"offset\":65536}]}]}",
                      m) &&
        m.path == "app.bin" && m.offset == 0x10000);
  CHECK(!parseManifest("{\"version\":\"1\",\"builds\":[{\"chipFamily\":\"ESP32-C3\",\"parts\":[{\"path\":\"c3.bin\","
                       "\"offset\":0}]}]}",
                       m) &&
        !parseManifest("<html>404</html>", m) && !parseManifest("{\"builds\":[]}", m) &&
        !parseManifest("{\"version\":\"1\",\"builds\":[", m));
  CHECK(parseManifest("{\"version\":\"v1.5\",\"builds\":[{\"chipFamily\":\"ESP32\",\"parts\":[{\"path\":\"x.bin\","
                      "\"offset\":0}]}]}",
                      m));
  o = offersOfManifest(MANIFEST, TARGET_ESPECTRUM, m, have);
  CHECK(o.size() == 1 && o[0].version == "1.5" && o[0].file == "ESPectrum.1.5.bin" && o[0].asset == "x.bin" &&
        o[0].state == OFFER_NEW && offerUrl(o[0]) == "https://example.com/firmware/espectrum/x.bin");
  have.files[TARGET_ESPECTRUM].insert("espectrum.1.5.bin");
  CHECK(offersOfManifest(MANIFEST, TARGET_ESPECTRUM, m, have)[0].state == OFFER_ON_CARD);
  CHECK(offersOfManifest(MANIFEST, TARGET_LOADER, m, have).empty());
}

static void testHid() {
  HidReport a, b, c;
  const uint8_t none[6] = {}, one[6] = { 0, 0x04, 0, 0, 0, 0 }, two[6] = { 0x05, 0x04, 0, 0, 0, 0 },
                roll[6] = { 1, 1, 1, 1, 1, 1 };
  CHECK(hidReport(0, none, 6, a) && a.count == 0);
  CHECK(hidReport(0x02, two, 6, b) && b.count == 2 && b.modifiers == 2);
  CHECK(!hidReport(0, roll, 6, c));
  CHECK(hidReport(0, nullptr, 0, c) && c.count == 0);
  std::string log;
  auto record = [&](uint8_t usage, bool down) {
    char t[8];
    snprintf(t, sizeof(t), "%c%02X ", down ? '+' : '-', usage);
    log += t;
  };
  hidChanges(a, b, record);
  CHECK(log == "+E1 +05 +04 ");  // left shift, 'b', 'a'
  log.clear();
  CHECK(hidReport(0, one, 6, c));
  hidChanges(b, c, record);
  CHECK(log == "-E1 -05 ");  // ups before downs, and 'a' stays down
  log.clear();
  hidChanges(c, c, record);
  CHECK(log.empty());
}

static void testBtShare() {
  char kind = 0;
  int index = -1;
  CHECK(btTagKey("42544C0F", kind, index) && kind == 'L' && index == 15);
  CHECK(btTagKey("42544403", kind, index) && kind == 'D' && index == 3);
  CHECK(!btTagKey("534D4952", kind, index) && !btTagKey("42544C0", kind, index) && !btTagKey("bp32", kind, index));
  CHECK(btKeyName('L', 2) == "42544C02" && btKeyName('D', 0) == "42544400");
  // records: seq_nr little endian, then the address (link keys) or addr_type and the address (LE)
  auto make = [](char kind, uint32_t seq, uint8_t last) {
    std::vector<uint8_t> d(kind == 'L' ? BT_LINK_KEY_SIZE : BT_LE_ENTRY_SIZE, 0x5A);
    for (int b = 0; b < 4; ++b) d[b] = seq >> (8 * b);
    int at = kind == 'L' ? 4 : 8;
    const uint8_t a[6] = { 0x98, 0xB6, 0xE9, 0x00, 0x00, last };
    memcpy(&d[at], a, 6);
    BtRecord r;
    CHECK(btRecord(kind, d.data(), d.size(), r));
    return r;
  };
  BtRecord r = make('L', 0x01020304, 7);
  CHECK(r.kind == 'L' && r.seq == 0x01020304 && r.addr[0] == 0x98 && r.addr[5] == 7 && r.data.size() == 32);
  CHECK(make('D', 9, 3).addr[5] == 3);
  std::vector<uint8_t> odd(100);
  CHECK(!btRecord('D', odd.data(), odd.size(), r) && !btRecord('L', odd.data(), 31, r) &&
        !btRecord('X', odd.data(), 32, r));
  // the newest of each kind, one per address, numbered again
  std::vector<BtRecord> all;
  for (int i = 1; i <= 6; ++i) all.push_back(make('L', i * 10, i));
  all.push_back(make('L', 5, 6));  // an older key of pad 6
  all.push_back(make('D', 40, 9));
  std::vector<BtRecord> kept = btKeep(all, 4);
  CHECK(kept.size() == 5);
  CHECK(kept[0].kind == 'L' && kept[0].addr[5] == 6 && kept[0].seq == 4 && kept[0].data[0] == 4);
  CHECK(kept[3].addr[5] == 3 && kept[3].seq == 1);
  CHECK(kept[4].kind == 'D' && kept[4].addr[5] == 9 && kept[4].seq == 1 && kept[4].data[0] == 1);
  CHECK(btWithout(kept, kept[0].addr).size() == 4);
  // MAC text as ESPectrum writes it
  uint8_t a[6];
  CHECK(btMacText(kept[0].addr) == "98:B6:E9:00:00:06");
  CHECK(btMacParse("98:b6:e9:00:00:06", a) && a[0] == 0x98 && a[5] == 6);
  CHECK(!btMacParse("", a) && !btMacParse("98:B6:E9:00:00", a) && !btMacParse("98-B6-E9-00-00-06", a));
  // slots of ESPectrum (joystick 1, joystick 2, keyboard): the pads by pairing order (the order of
  // the loader), a keyboard of the loader in the keyboard slot
  std::string slot[BT_SLOTS] = { "", "98:B6:E9:00:00:05", "", "" };
  btSlots(slot, kept, { "98:B6:E9:00:00:06" }, {},
          { "98:B6:E9:00:00:03", "98:B6:E9:00:00:04", "98:B6:E9:00:00:05", "98:B6:E9:00:00:06" });
  CHECK(slot[0] == "98:B6:E9:00:00:03" && slot[1] == "98:B6:E9:00:00:04" && slot[2] == "98:B6:E9:00:00:06");
  // without an order, newest first; a device no longer there leaves its slot; the keyboard slot is kept
  std::string gone[BT_SLOTS] = { "98:B6:E9:00:00:01", "garbage", "98:b6:e9:00:00:04", "" };
  btSlots(gone, kept, {}, {}, {});
  CHECK(gone[0] == "98:B6:E9:00:00:06" && gone[1] == "98:B6:E9:00:00:05" && gone[2] == "98:B6:E9:00:00:04");
  std::string moved[BT_SLOTS] = { "98:B6:E9:00:00:06", "", "", "" };  // a keyboard found in a joystick slot
  btSlots(moved, kept, { "98:B6:E9:00:00:06" }, {}, { "98:B6:E9:00:00:05", "98:B6:E9:00:00:04" });
  CHECK(moved[0] == "98:B6:E9:00:00:05" && moved[1] == "98:B6:E9:00:00:04" && moved[2] == "98:B6:E9:00:00:06");
  std::string none[BT_SLOTS] = { "", "", "", "" };
  btSlots(none, std::vector<BtRecord>(), {}, {}, {});
  CHECK(none[0].empty() && none[1].empty() && none[2].empty() && none[3].empty());
  // a Wii pad paired here leaves no record (PIN pairing): it still takes a slot
  std::string wii[BT_SLOTS] = { "", "", "", "" };
  btSlots(wii, std::vector<BtRecord>(), {}, {}, { "00:1F:32:00:00:01" });
  CHECK(wii[0] == "00:1F:32:00:00:01" && wii[1].empty() && wii[2].empty() && wii[3].empty());
  // a mouse of the loader goes to the mouse slot, never to a joystick one; a mouse slot no longer
  // there is emptied
  std::string mouse[BT_SLOTS] = { "", "", "", "98:B6:E9:00:00:01" };
  btSlots(mouse, kept, { "98:B6:E9:00:00:06" }, { "98:B6:E9:00:00:03" },
          { "98:B6:E9:00:00:03", "98:B6:E9:00:00:04", "98:B6:E9:00:00:05", "98:B6:E9:00:00:06" });
  CHECK(mouse[0] == "98:B6:E9:00:00:04" && mouse[1] == "98:B6:E9:00:00:05" && mouse[2] == "98:B6:E9:00:00:06" &&
        mouse[3] == "98:B6:E9:00:00:03");
  std::string noMouse[BT_SLOTS] = { "", "", "", "98:B6:E9:00:00:01" };
  btSlots(noMouse, kept, {}, {}, {});
  CHECK(noMouse[3].empty());
}

static void testPads() {
  int pad;
  PadButton b;
  // ESPjoy: 0xE2 0x40..0x4B pad 1, 0x4C..0x57 pad 2, in PadButton order
  CHECK(espjoyButton(0x40, pad, b) && pad == 0 && b == PAD_LEFT);
  CHECK(espjoyButton(0x46, pad, b) && pad == 0 && b == PAD_A);
  CHECK(espjoyButton(0x4B, pad, b) && pad == 0 && b == PAD_Z);
  CHECK(espjoyButton(0x4C, pad, b) && pad == 1 && b == PAD_LEFT);
  CHECK(espjoyButton(0x50, pad, b) && pad == 1 && b == PAD_START);
  CHECK(espjoyButton(0x57, pad, b) && pad == 1 && b == PAD_Z);
  CHECK(!espjoyButton(0x3F, pad, b) && !espjoyButton(0x58, pad, b) && !espjoyButton(0x75, pad, b));
  // what each button does on the screens
  const PadKind DB9 = PADKIND_DB9, BT = PADKIND_BLUETOOTH;
  const PadScreen MENU = PADSCREEN_MENU, WIFI = PADSCREEN_WIFI, OTHER = PADSCREEN_OTHER;
  for (PadKind kind : { DB9, BT })
    for (PadScreen s : { MENU, WIFI, OTHER })
      CHECK(padKey(PAD_UP, kind, s) == PADKEY_UP && padKey(PAD_DOWN, kind, s) == PADKEY_DOWN &&
            padKey(PAD_LEFT, kind, s) == PADKEY_LEFT && padKey(PAD_RIGHT, kind, s) == PADKEY_RIGHT);
  // a DB9 joystick (Mega Drive) in the menu: A boot, B video, MODE WiFi, C screenshot, Z filter, Y Bluetooth,
  // START options; X (over A) nothing
  CHECK(padKey(PAD_A, DB9, MENU) == PADKEY_ENTER && padKey(PAD_B, DB9, MENU) == PADKEY_VIDEO &&
        padKey(PAD_MODE, DB9, MENU) == PADKEY_WIFI && padKey(PAD_C, DB9, MENU) == PADKEY_SCREENSHOT &&
        padKey(PAD_Z, DB9, MENU) == PADKEY_FILTER && padKey(PAD_Y, DB9, MENU) == PADKEY_BLUETOOTH &&
        padKey(PAD_START, DB9, MENU) == PADKEY_OPTIONS && padKey(PAD_X, DB9, MENU) == PADKEY_NONE);
  // the WiFi mode: A versions (update), B back, MODE networks, C screenshot
  CHECK(padKey(PAD_A, DB9, WIFI) == PADKEY_VERSIONS && padKey(PAD_B, DB9, WIFI) == PADKEY_ESCAPE &&
        padKey(PAD_MODE, DB9, WIFI) == PADKEY_NETWORKS && padKey(PAD_C, DB9, WIFI) == PADKEY_SCREENSHOT &&
        padKey(PAD_Z, DB9, WIFI) == PADKEY_NONE && padKey(PAD_START, DB9, WIFI) == PADKEY_NONE);
  // any other screen: A yes, B back; START and MODE as their keys (the keyboard of the screen uses them)
  CHECK(padKey(PAD_A, DB9, OTHER) == PADKEY_ENTER && padKey(PAD_B, DB9, OTHER) == PADKEY_ESCAPE &&
        padKey(PAD_X, DB9, OTHER) == PADKEY_NONE && padKey(PAD_START, DB9, OTHER) == PADKEY_OPTIONS &&
        padKey(PAD_MODE, DB9, OTHER) == PADKEY_WIFI && padKey(PAD_C, DB9, OTHER) == PADKEY_SCREENSHOT);
  // a Bluetooth pad: X filters in the menu, CAPTURE (Z) takes the screenshot, X and Y answer elsewhere
  CHECK(padKey(PAD_X, BT, MENU) == PADKEY_FILTER && padKey(PAD_Z, BT, MENU) == PADKEY_SCREENSHOT &&
        padKey(PAD_Y, BT, MENU) == PADKEY_BLUETOOTH && padKey(PAD_X, BT, OTHER) == PADKEY_ENTER &&
        padKey(PAD_Y, BT, OTHER) == PADKEY_ESCAPE && padKey(PAD_MODE, BT, WIFI) == PADKEY_NETWORKS);
  // the names the texts give them
  CHECK(std::string(padButtonFor(PADKEY_FILTER, DB9, MENU)) == "Z" &&
        std::string(padButtonFor(PADKEY_FILTER, BT, MENU)) == "X" &&
        std::string(padButtonFor(PADKEY_WIFI, BT, MENU)) == "SELECT" &&
        std::string(padButtonFor(PADKEY_NETWORKS, DB9, WIFI)) == "MODE" &&
        std::string(padButtonFor(PADKEY_ENTER, BT, OTHER)) == "A" &&
        std::string(padButtonFor(PADKEY_SCREENSHOT, BT, MENU)) == "CAPTURE" &&
        std::string(padButtonFor(PADKEY_SCREENSHOT, DB9, MENU)) == "C" &&
        padButtonFor(PADKEY_FILTER, DB9, WIFI) == nullptr);
  CHECK(std::string(padButtonName(PAD_A)) == "A");
  // the keys a text names, as the buttons that do them on its screen
  CHECK(keyNames("N Networks   U Check versions   ESC Back", false, DB9, WIFI) ==
        "MODE Networks   A Check versions   B Back");
  CHECK(keyNames("12 new versions: U to see them", false, DB9, WIFI) == "12 new versions: A to see them");
  CHECK(keyNames("Copy them, or W for WiFi", false, BT, MENU) == "Copy them, or SELECT for WiFi" &&
        keyNames("Copy them, or W for WiFi", false, DB9, MENU) == "Copy them, or MODE for WiFi");
  CHECK(keyNames("ENTER Choose   R Search again   ESC Back", false, DB9, OTHER) ==
        "A Choose   START Search again   B Back");
  CHECK(keyNames("ESC: back", true, PADKIND_NONE, OTHER) == "BREAK: back" &&
        keyNames("O loader encontrou: ENTER", false, DB9, OTHER) == "O loader encontrou: A");  // O is a word
  CHECK(keyNames("N Networks", false, PADKIND_NONE, WIFI) == "N Networks");
  // a joystick of Atari type: fire 1 (B) and fire 2 (C), fire 2 with a direction or fire 1
  const PadKind ATARI = PADKIND_ATARI;
  CHECK(padKey(PAD_B, ATARI, MENU) == PADKEY_ENTER && padKey(PAD_C, ATARI, MENU) == PADKEY_OPTIONS &&
        padKey(PAD_B, ATARI, OTHER) == PADKEY_ENTER && padKey(PAD_C, ATARI, OTHER) == PADKEY_ESCAPE &&
        padKey(PAD_B, ATARI, WIFI) == PADKEY_VERSIONS && padKey(PAD_C, ATARI, WIFI) == PADKEY_ESCAPE &&
        padKey(PAD_UP, ATARI, MENU) == PADKEY_UP && padKey(PAD_A, ATARI, MENU) == PADKEY_NONE);
  CHECK(padAtariCombo(PAD_UP, MENU) == PADKEY_WIFI && padAtariCombo(PAD_DOWN, MENU) == PADKEY_VIDEO &&
        padAtariCombo(PAD_LEFT, MENU) == PADKEY_FILTER && padAtariCombo(PAD_RIGHT, MENU) == PADKEY_BLUETOOTH &&
        padAtariCombo(PAD_B, OTHER) == PADKEY_SCREENSHOT && padAtariCombo(PAD_UP, WIFI) == PADKEY_NETWORKS &&
        padAtariCombo(PAD_UP, OTHER) == PADKEY_NONE);
  CHECK(std::string(padButtonFor(PADKEY_ENTER, ATARI, MENU)) == "1" &&
        std::string(padButtonFor(PADKEY_OPTIONS, ATARI, MENU)) == "2" &&
        std::string(padButtonFor(PADKEY_WIFI, ATARI, MENU)) == "2+" PAD_ARROW_UP &&
        std::string(padButtonFor(PADKEY_SCREENSHOT, ATARI, MENU)) == "2+1" &&
        padButtonFor(PADKEY_FILTER, ATARI, OTHER) == nullptr);
  CHECK(keyNames("N Networks   U Check versions   ESC Back", false, ATARI, WIFI) ==
        "2+" PAD_ARROW_UP " Networks   1 Check versions   2 Back");
  // Bluetooth pads (Bluepad32 values): D-pad, the left stick past half its travel, buttons
  auto bit = [](PadButton b) { return (uint16_t)(1 << b); };
  CHECK(btPadMask(0, 0, 0, 0, 0) == 0);
  CHECK(btPadMask(1, 0, 0, 0, 0) == bit(PAD_UP) && btPadMask(2, 0, 0, 0, 0) == bit(PAD_DOWN));
  CHECK(btPadMask(4, 0, 0, 0, 0) == bit(PAD_RIGHT) && btPadMask(8, 0, 0, 0, 0) == bit(PAD_LEFT));
  CHECK(btPadMask(0, 0, 0, -400, 0) == bit(PAD_LEFT) && btPadMask(0, 0, 0, 400, 0) == bit(PAD_RIGHT));
  CHECK(btPadMask(0, 0, 0, 0, -400) == bit(PAD_UP) && btPadMask(0, 0, 0, 0, 400) == bit(PAD_DOWN));
  CHECK(btPadMask(0, 0, 0, 200, -200) == 0);  // a stick that does not rest at the centre
  CHECK(btPadMask(0, 1, 0, 0, 0) == bit(PAD_A) && btPadMask(0, 2, 0, 0, 0) == bit(PAD_B));
  CHECK(btPadMask(0, 4, 0, 0, 0) == bit(PAD_X) && btPadMask(0, 8, 0, 0, 0) == bit(PAD_Y));
  CHECK(btPadMask(0, 0x30, 1, 0, 0) == 0);  // shoulder buttons and the system button: nothing
  CHECK(btPadMask(0, 0, 2, 0, 0) == bit(PAD_MODE) && btPadMask(0, 0, 4, 0, 0) == bit(PAD_START) &&
        btPadMask(0, 0, 8, 0, 0) == bit(PAD_Z));
  CHECK(btPadMask(5, 3, 0, 0, 0) == (bit(PAD_UP) | bit(PAD_RIGHT) | bit(PAD_A) | bit(PAD_B)));
}

// Every text fits its place on the screen, in every language and with every keyboard: what was
// checked by eye on the previews. Widths in characters of the small font (6 pixels) unless said.
static void testTextWidths() {
  int bad = 0;  // the texts that do not fit, all of them listed
  auto fits = [&](const char * what, Lang l, std::string const & text, int chars) {
    if (textChars(text) <= chars) return;
    printf("  too long (%d > %d) %s [%s]: %s\n", textChars(text), chars, what, LANG_CODE[l], text.c_str());
    ++bad;
  };
  auto fill = [](const char * format, const char * value) {
    std::string s = format;
    size_t at = s.find('%');
    if (at != std::string::npos) s.replace(at, 2, value);
    return s;
  };
  for (int li = 0; li < LANG_COUNT; ++li) {
    Lang l = (Lang)li;
    // keys grid of the menu: 316 pixels, at least 4 between columns
    for (int k = 0; k < 6; ++k) {
      KeysGrid g = keysGrid(l, k & 1, (PadKind)(k / 2));
      if (g.width + 3 * 4 > 316) {
        printf("  keys grid too wide (%d) [%s] keyboard %d\n", g.width, LANG_CODE[l], k);
        ++bad;
      }
    }
    // big font (8 pixels, 40 characters): titles and the countdown in place of the subtitle
    for (Str s : { S_SELECT, S_OPTIONS, S_KEYS, S_VIDEO_TITLE }) fits("title", l, STRINGS[s][l], 40);
    fits("countdown", l, fill(STRINGS[S_AUTOBOOT][l], "30"), 40);
    // menu without emulator images: centred where the cards go (320 pixels)
    fits("no images", l, STRINGS[S_NO_BIN][l], 38);
    fits("no images hint", l, STRINGS[S_NO_BIN_HINT][l], 52);
    // options: checkboxes from x 44 to the right of the row (308); values: text from x 26, the longest
    // value of the row ("< ... >") right-aligned at 300, at least 4 pixels between them
    for (Str s : { S_OPT_VERIFY, S_OPT_SYNC, S_OPT_JOYSYNC, S_OPT_RSTOFF, S_OPT_LOG, S_OPT_PRERELEASES, S_OPT_CSYNC,
                   S_OPT_STARTMSG, S_OPT_LOADER_OFFER, S_OPT_UPDATE_CHECK })
      fits("option", l, STRINGS[s][l], 44);
    std::string off = STRINGS[S_OFF][l];
    struct {
      Str label;
      std::string value;
    } rows[] = { { S_OPT_LANGUAGE, "Português" },
                 { S_OPT_AUTOBOOT, textChars(off) > 4 ? off : std::string("30 s") },
                 { S_OPT_SAVER, fill(STRINGS[S_MINUTES][l], "60") },
                 { S_OPT_SCAN, "10 s" },
                 { S_OPT_CENTER_X, "-16" },
                 { S_OPT_CENTER_Y, "-16" } };
    for (auto const & r : rows) {
      int value = textChars("< " + r.value + " >") * 6;
      fits("option with value", l, STRINGS[r.label][l], (300 - value - 4 - 26) / 6);
    }
    // help (F1): from x 96; rows with a joystick button stop at its column (x 280)
    for (int r = 0; r < 13; ++r) {
      bool button = r == 0 || r == 1 || r == 4 || r == 9 || r == 11;
      fits("help row", l, STRINGS[S_H_EMULATOR + r][l], button ? (280 - 96) / 6 : (318 - 96) / 6);
    }
    // Bluetooth screen: rows from x 44 to 300, a pad with its name (24) and its state at the right
    fits("title", l, STRINGS[S_H_BLUETOOTH][l], 40);
    fits("title", l, STRINGS[S_FIRST_LANG_TITLE][l], 40);
    fits("first language help", l, STRINGS[S_FIRST_LANG_HELP][l], 53);
    fits("first language time", l, fill(STRINGS[S_FIRST_LANG_LEFT][l], "10"), 46);
    for (Str s : { S_SEC_GENERAL, S_SEC_VIDEO, S_SEC_EMULATORS, S_SEC_UPDATES, S_SEC_BLUETOOTH })
      fits("section", l, STRINGS[s][l], 40);
    fits("option", l, STRINGS[S_H_BLUETOOTH][l], (288 - 26) / 6);
    fits("bluetooth row", l, std::string(STRINGS[S_BT_PAIR][l]) + " 60 s", (300 - 44) / 6);
    fits("bluetooth row", l, STRINGS[S_BT_NONE][l], (300 - 44) / 6);
    fits("bluetooth row", l, std::string("Bluetooth ") + STRINGS[S_BT_STARTING][l], (300 - 44) / 6);
    fits("bluetooth pad", l, std::string(STRINGS[S_BT_CONNECTED][l]) + " (2)",
         (300 - 16 - 44) / 6 - 24 - 1);  // and its battery
    fits("bluetooth pad", l, STRINGS[S_BT_NOT_CONNECTED][l], (300 - 44) / 6 - 24 - 1);
    fits("bluetooth row", l, STRINGS[S_BT_SHARE][l], (300 - 44) / 6);
    fits("bluetooth heading", l, STRINGS[S_BT_PAIRED][l], 48);
    for (Str s : { S_BT_PAIR_HINT, S_BT_FAILED }) fits("bluetooth state", l, STRINGS[s][l], 53);
    fits("question", l, STRINGS[S_BT_Q_FORGET][l], 33);
    fits("question over two lines", l, STRINGS[S_Q_FORCE][l], 2 * 44 - 10);
    // start-up rows: label from x 40, a dot, value up to 18 characters ending at x 280 (8 pixels each)
    for (Str s : { S_SPLASH_CARD, S_SPLASH_BOARD, S_SPLASH_VIDEO, S_SPLASH_EMULATORS, S_SPLASH_VERSIONS })
      fits("start-up row", l, STRINGS[s][l], (240 - 8 - 16 * 8) / 8);
    // lines of help at the bottom, small font across the screen, with every device: keyboard, membrane,
    // DB9 joystick, Bluetooth pad (with or without the membrane); each text on its screen
    for (int k = 0; k < 6; ++k) {
      bool membrane = k & 1;
      PadKind pad = (PadKind)(k / 2);
      auto named = [&](const char * text, PadScreen screen) { return keyNames(text, membrane, pad, screen); };
      for (Str s : { S_OPT_HELP, S_VIDEO_HELP, S_VIDEO_BOOTKEYS, S_H_CLOSE, S_BT_HELP, S_BT_HELP_FORGET })
        fits("help line", l, named(STRINGS[s][l], PADSCREEN_OTHER), 53);
      fits("menu hint", l, named(STRINGS[S_NO_BIN_HINT][l], PADSCREEN_MENU), 53);
      for (NStr s : { N_LIST_HELP, N_VERSIONS_HELP, N_INPUT_HELP, N_OSK_HELP })
        fits("network help line", l, named(NSTRINGS[s][l], PADSCREEN_OTHER), 53);
      if (pad != PADKIND_BLUETOOTH) {  // the WiFi mode has no Bluetooth: a keyboard or a DB9 joystick
        fits("network help line", l, named(NSTRINGS[N_HELP][l], PADSCREEN_WIFI), 53);
        {
          std::string line = named(NSTRINGS[N_FOUND_NEW][l], PADSCREEN_WIFI);
          line.replace(line.find("%d"), 2, "12");
          fits("versions line", l, line, 53);
        }
      }
      fits("yes / no", l, named(STRINGS[S_YES_NO][l], PADSCREEN_OTHER), 40);
      // the video mode: START sets it in the emulators too, from x 48
      fits("video sync", l, (pad ? std::string("START") : "") + (STRINGS[S_VIDEO_SYNC][l] + (pad ? 1 : 0)),
           (320 - 48) / 6);
    }
    // steps of the search for versions (network app): title 13, state 19 characters (8 pixels)
    fits("search step", l, NSTRINGS[N_SCAN_CLOCK][l], 13);
    fits("search line", l, NSTRINGS[N_SCAN_CLOCK_LONG][l], 53);
    for (Str s : { S_STEP_CARD, S_STEP_LOGOS, S_STEP_FINGERPRINTS, S_STEP_BLUETOOTH })
      fits("start-up step", l, STRINGS[s][l], 42);
    for (NStr s : { N_LOADER_ASK, N_FIRST_ASK }) fits("question keys", l, NSTRINGS[s][l], 53);
    for (NStr s : { N_FIT_UNKNOWN, N_FIT_NO }) fits("version label", l, NSTRINGS[s][l], 15);
    for (NStr s : { N_FIT_WHY_UNKNOWN, N_FIT_WHY_PSRAM, N_FIT_WHY_KEYBOARD, N_FIT_WHY_LAYOUT, N_FIT_ASK, N_FIT_KEYS })
      fits("version warning", l, NSTRINGS[s][l], 48);
    for (NStr s : { N_FIT_WHY_UNKNOWN2, N_FIT_WHY_PSRAM2, N_FIT_WHY_KEYBOARD2, N_FIT_WHY_LAYOUT2 })
      fits("version warning, second line", l, NSTRINGS[s][l], 50);
    for (NStr s : { N_SCAN_WAITING, N_SCAN_CONNECTING, N_SCAN_ERROR }) fits("search state", l, NSTRINGS[s][l], 19);
    fits("search state", l, fill(NSTRINGS[N_SCAN_RECEIVING][l], "1023 KB"), 19);
    char found[64];
    snprintf(found, sizeof(found), NSTRINGS[N_SCAN_FOUND][l], 99, 99);
    fits("search state", l, found, 19);
  }
  CHECK(bad == 0);
}

// Extra emulators of loader.ini: parsed, kept by Config, in the catalogue, on the web page, offered
static void testExtraEmulators() {
  EmulatorInfo e;
  CHECK(!parseExtraEmulator("", e) && !parseExtraEmulator("my emu", e) && !parseExtraEmulator("ESPectrum|x", e));
  CHECK(parseExtraEmulator(" MyEmu ", e) && e.key == "myemu" && e.title == "MyEmu" && e.extra && e.files.empty());
  CHECK(parseExtraEmulator(
            "myemu | My Emu | ZX Spectrum | 48K · 128K | someone/myemu | full.bin, full_lite.bin : lite ,", e) &&
        e.key == "myemu" && e.title == "My Emu" && e.system == "ZX Spectrum" && e.models == "48K · 128K" &&
        e.repo == "someone/myemu" && e.files.size() == 2 && e.files[0].first == "full.bin" &&
        e.files[0].second.empty() && e.files[1].first == "full_lite.bin" && e.files[1].second == "lite");
  CHECK(parseExtraEmulator("coupesp | CoupESP | SAM Coupé | | | | https://example.com/coupesp/manifest.json", e) &&
        e.repo.empty() && e.files.empty() && e.web == "https://example.com/coupesp/manifest.json" &&
        parseExtraEmulator("myemu", e) && e.web.empty());

  write(SD_ROOT "/loader.ini",
        "extra_emulator1=myemu|My Emu|ZX Spectrum|48K|someone/myemu|full.bin,full_lite.bin:lite\n"
        "extra_emulator2=other\nextra_emulator3=myemu|again\nextra_emulator17=toomany\nextra_emulator05=zero\nextra_"
        "emulator16=last\nextra_emulator4=bad name\n");
  Config c;
  c.load();
  // the web installers of the built-in emulators: given unless loader.ini says otherwise
  CHECK(c.emulatorWeb[0].find("/espectrum/manifest.json") != std::string::npos &&
        c.emulatorWeb[2].find("speccy.org/flash/mspx") != std::string::npos);
  CHECK(c.extraEmulators.size() == 4 && emulators().size() == 6 && emulators()[3].key == "myemu" &&
        emulators()[5].key == "last" && emulators()[4].key == "other" && emulatorIndex("MYEMU") == 3 &&
        findEmulator("toomany") == nullptr);
  CHECK(c.save() && read(SD_ROOT "/loader.ini").find("extra_emulator1=myemu|My Emu") != std::string::npos);

  // the catalogue: its folder, after the built-in ones; the version after its name or its folder
  std::string dir = std::string(FIRMWARES_DIR) + "/myemu";
  mkdir(dir.c_str(), 0777);
  write(dir + "/My Emu.2606232359.bin", "x");
  write(dir + "/myemu-1.2.bin", "x");
  std::vector<Emulator> list = scanCatalog();
  auto m = std::find_if(list.begin(), list.end(), [](Emulator const & x) { return x.key == "myemu"; });
  CHECK(m != list.end() && m->title == "My Emu" && m->system == "ZX Spectrum" && m->models == "48K" &&
        m->versions.size() == 2 && m - list.begin() == (int)list.size() - 1);
  CHECK(versionOfId("myemu/My Emu.2606232359") == "2606232359" && versionOfId("myemu/myemu-1.2") == "1.2");
  CHECK(!firmwarePath("myemu/x.bin", true).empty() && firmwarePath("nothing/x.bin", true).empty());

  // offers: the files of the list, the version from the tag, saved with it in the name
  auto release = [](const char * tag, bool pre, std::vector<std::string> names) {
    Release r;
    r.tag = tag;
    r.prerelease = pre;
    for (auto const & n : names) {
      ReleaseAsset a;
      a.name = n;
      a.size = 1;
      r.assets.push_back(a);
    }
    return r;
  };
  Installed have;
  have.files[4].insert("my emu.2606232359.bin");
  std::vector<Release> rel = { release("v2606232359", false, { "full.bin", "full_lite.bin", "firmware.upg" }) };
  std::vector<Offer> o = offersOf("someone/myemu", 4, rel, false, have);
  CHECK(o.size() == 2 && o[0].version == "2606232359" && o[0].file == "My Emu.2606232359.bin" &&
        o[0].state == OFFER_ON_CARD && o[0].asset == "full.bin" && o[1].version == "2606232359.lite" &&
        o[1].file == "My Emu.2606232359.lite.bin" && o[1].state == OFFER_NEW && targetKey(4) == "myemu" &&
        targetTitle(4) == "My Emu");
  // without a list: the .bin and .zip files named after it
  rel = { release("v3", false, { "other-3.bin", "other-3.zip", "firmware.bin" }) };
  o = offersOf("someone/other", 5, rel, false, have);
  CHECK(o.size() == 2 && o[0].version == "3" && o[0].file == "other-3.bin");

  remove((dir + "/My Emu.2606232359.bin").c_str());
  remove((dir + "/myemu-1.2.bin").c_str());
  rmdir(dir.c_str());
  remove(SD_ROOT "/loader.ini");
  setExtraEmulators({});
  CHECK(emulators().size() == 3);
}

// Logos on the card: checked whole before the menu uses them
static void testLogos() {
  std::string ok = std::string("IMG2") + std::string("\x03\x00\x02\x00", 4) + std::string("\x04\xC3\x02\x00", 4);
  int w = 0, h = 0;
  CHECK(checkLogo((const uint8_t *)ok.data(), ok.size(), w, h) && w == 3 && h == 2);
  std::string shortOne = ok.substr(0, ok.size() - 2), zero = ok;
  zero[8] = 0;
  std::string big = std::string("IMG2") + std::string("\x61\x00\x01\x00", 4) + std::string("\x61\xC3", 2);  // 97 wide
  CHECK(!checkLogo((const uint8_t *)shortOne.data(), shortOne.size(), w, h) &&
        !checkLogo((const uint8_t *)zero.data(), zero.size(), w, h) &&
        !checkLogo((const uint8_t *)big.data(), big.size(), w, h) && !checkLogo(nullptr, 0, w, h));
  CHECK(logoPath("myemu") == LOGOS_DIR "/myemu.img" && logoPath("../x").empty() && logoPath("").empty());
  mkdir(LOGOS_DIR, 0777);
  write(LOGOS_DIR "/myemu.img", ok);
  write(LOGOS_DIR "/bad.img", shortOne);
  CHECK(readLogo("myemu") == ok && readLogo("bad").empty() && readLogo("none").empty());
  remove(LOGOS_DIR "/myemu.img");
  remove(LOGOS_DIR "/bad.img");
  rmdir(LOGOS_DIR);
}

// the settings of an NVS partition made by ESP-IDF (tests/data/nvs-sample.csv)
static void testNvsRead() {
  std::string data = read(NVS_SAMPLE);
  CHECK(data.size() == 0x6000);
  NvsReader reader = [&](uint32_t offset, uint8_t * out, uint32_t length) {
    if (offset + length > data.size()) return false;
    memcpy(out, data.data() + offset, length);
    return true;
  };
  std::vector<NvsSetting> s;
  CHECK(nvsSettings(reader, data.size(), s));
  auto text = [](NvsSetting const & n) { return n.space + "/" + n.key + " " + n.type + " " + n.value; };
  std::string all;
  for (auto const & n : s) all += text(n) + "\n";
  CHECK(all == "cpcesp/PS2Dev2 u8 1\n"
               "cpcesp/pairs blob 3000 bytes, sha256 5f8f56d6cb3d\n"
               "espectrum/CenterH i8 -3\n"
               "espectrum/arch str 128K\n"
               "espectrum/big u32 4000000000\n"
               "espectrum/neg i64 -5\n"
               "espectrum/videomode u8 2\n");
  if (all.find("videomode") == std::string::npos) printf("%s", all.c_str());
  NvsReader failing = [](uint32_t, uint8_t *, uint32_t) { return false; };
  CHECK(!nvsSettings(failing, 0x6000, s));
}

// The NVS editor: checks of a change, pending changes kept in a file, and how they show
static void testNvsEdit() {
  NvsEdit a = { false, "storage", "videomode", "u8", "007" };
  CHECK(nvsEditCheck(a).empty() && a.value == "7");
  NvsEdit b = { false, "storage", "videomode", "u8", "256" };
  CHECK(nvsEditCheck(b) == "value");
  NvsEdit c = { false, "storage", "a_key_too_long_x", "u8", "1" };
  CHECK(nvsEditCheck(c) == "key");
  NvsEdit d = { false, "", "k", "u8", "1" };
  CHECK(nvsEditCheck(d) == "space");
  NvsEdit e = { false, "storage", "k", "blob", "1" };
  CHECK(nvsEditCheck(e) == "type");
  NvsEdit f = { false, "storage", "romSet", "str", "line\nbreak" };
  CHECK(nvsEditCheck(f) == "value");
  NvsEdit g = { false, "storage", "k", "i32", "-2147483648" };
  CHECK(nvsEditCheck(g).empty());
  NvsEdit h = { true, "storage", "slog", "", "" };
  CHECK(nvsEditCheck(h).empty());

  std::string path = SD_ROOT "/nvs.edits";
  remove(path.c_str());
  CHECK(nvsEditsRead(path).empty());
  NvsEdit set1 = { false, "storage", "videomode", "u8", "2" };
  NvsEdit set2 = { false, "storage", "videomode", "u8", "1" };
  NvsEdit add = { false, "storage", "StartMsg", "str", "false" };
  CHECK(nvsEditsAdd(path, { set1, add }) && nvsEditsAdd(path, { set2, h }));
  std::vector<NvsEdit> parsed;
  std::string bad;
  CHECK(nvsEditsParse("set\tstorage\tvideomode\tu8\t2\r\nerase\tstorage\tslog\t\t\n\n", parsed, bad) &&
        parsed.size() == 2 && parsed[1].erase);
  parsed.clear();
  CHECK(!nvsEditsParse("set\tstorage\tvideomode\tu8\t999\n", parsed, bad) && bad == "value");
  CHECK(!nvsEditsParse("change\tstorage\tk\tu8\t1\n", parsed, bad) && bad == "line");
  std::vector<NvsEdit> edits = nvsEditsRead(path);
  CHECK(edits.size() == 3 && edits[0].key == "StartMsg" && edits[1].value == "1" && edits[2].erase);

  std::vector<NvsSetting> s = { { "storage", "arch", "str", "48K" },
                                { "storage", "slog", "str", "true" },
                                { "storage", "videomode", "u8", "0" } };
  std::vector<bool> pending;
  nvsEditsOverlay(s, edits, pending);
  CHECK(s.size() == 4 && pending.size() == 4);
  CHECK(!pending[0] && pending[1] && s[1].type == "erase" && pending[2] && s[2].value == "1");
  CHECK(pending[3] && s[3].key == "StartMsg" && s[3].value == "false");

  CHECK(nvsEditsForget(path, "storage", "videomode") && nvsEditsRead(path).size() == 2);
  CHECK(nvsEditsForget(path, "", "") && nvsEditsRead(path).empty());
  FILE * gone = fopen(path.c_str(), "r");
  CHECK(!gone);
  if (gone) fclose(gone);
}

// Versions in the order they were published: an undated one keeps its place next to the one under it
static void testSortByDate() {
  auto v = [](const char * version, uint32_t date) {
    Version x = { std::string("e/") + version, version, "", STAGE_RELEASE, -1, CHECK_PENDING, nullptr };
    x.date = date;
    return x;
  };
  // sorted by version as scanCatalog leaves them: MSPX 0.27.683 was published before 0.1
  std::vector<Version> list = { v("0.27.683.1", 20260604), v("0.27.683", 20260602), v("0.1", 20260628) };
  sortByDate(list);
  CHECK(list[0].version == "0.1" && list[1].version == "0.27.683.1" && list[2].version == "0.27.683");
  std::vector<Version> zx = { v("1.5", 20261208), v("1.5.pr4", 20260405), v("1.5.pr3", 0),
                              v("1.5.pr2", 0),    v("1.4.15", 20260301),  v("1.4.14", 20251116) };
  sortByDate(zx);
  CHECK(zx[0].version == "1.5" && zx[2].version == "1.5.pr3" && zx[3].version == "1.5.pr2" &&
        zx[4].version == "1.4.15" && zx[5].version == "1.4.14");
}

// A version on the card known by the fingerprint the cache has of its file, whatever its name
static void testFileFit() {
  std::string dir = std::string(SD_ROOT) + "/.loader", cache = dir + "/cache";
  mkdir(dir.c_str(), 0777);
  mkdir(cache.c_str(), 0777);
  std::string file = std::string(SD_ROOT) + "/ESPectrum.1.0rc1.hotfix1.bin";
  write(file, "an image");
  struct stat st;
  CHECK(stat(file.c_str(), &st) == 0);
  char hex[65] = "";
  for (int i = 0; i < dbCount(); ++i)  // 1.4.15 in the database: it does not read the ESPectrum+ keyboard
    if (std::string(dbEntry(i).emulator) == "espectrum" && std::string(dbEntry(i).version) == "1.4.15") {
      for (int k = 0; k < 32; ++k) snprintf(hex + k * 2, 3, "%02x", dbEntry(i).sha[k]);
      break;
    }
  std::string old = read(cache + "/fingerprints.cache");
  write(cache + "/fingerprints.cache", old + std::to_string((unsigned long)st.st_size) + " " +
                                           std::to_string((unsigned long)st.st_mtime) + " " + hex + " 0 " + file +
                                           "\n");
  HostBoard plain, plus;
  plus.zxBoard = plus.espectrumPlus = true;
  uint8_t sha[32];
  CHECK(cachedDigest(file, sha) && fileFit("espectrum", file, plain) == FIT_OK);
  CHECK(fileFit("espectrum", file, plus) == FIT_NO_KEYBOARD && fileFit("cpcesp", file, plain) == FIT_UNKNOWN);
  write(file, "another image, of another size");  // not the file the cache knows any more
  CHECK(!cachedDigest(file, sha) && fileFit("espectrum", file, plain) == FIT_UNKNOWN);
  write(cache + "/fingerprints.cache", old);
  remove(file.c_str());
}

// The keyboard on the screen of the WiFi mode: every printable character, the cursor, the keys
static void testOsk() {
  std::string all;
  for (int p = 0; p < OSK_PAGES; ++p)
    for (int r = 0; r < OSK_ROWS; ++r)
      for (int c = 0; c < OSK_COLS; ++c) {
        char ch = oskChar(p, r, c);
        CHECK(ch >= 33 && ch < 127);  // a printable character in every place (the space has its key)
        all += ch;
      }
  for (char ch = 33; ch < 127; ++ch) CHECK(all.find(ch) != std::string::npos);
  CHECK(oskChar(OSK_LOWER, 1, 0) == 'q' && oskChar(OSK_UPPER, 1, 0) == 'Q' && oskChar(3, 0, 0) == 0);
  // round at the edges; between the characters and the keys, the place under or over
  Osk k;
  oskMove(k, -1, 0);
  CHECK(k.row == 0 && k.col == 9);
  oskMove(k, 0, -1);
  CHECK(k.row == OSK_KEY_ROW && k.col == OSK_OK);
  oskMove(k, 0, 1);
  CHECK(k.row == 0 && k.col == 9);
  k.col = 5;
  oskMove(k, 0, -1);
  CHECK(k.row == OSK_KEY_ROW && k.col == OSK_SPACE);
  oskMove(k, 1, 0);
  CHECK(k.col == OSK_DELETE);
  oskMove(k, -2, 0);
  CHECK(k.col == OSK_SYMBOLS);
  oskMove(k, 0, -1);
  CHECK(k.row == 3 && k.col == 2);
  // what the keys do
  std::string text;
  bool shown = false;
  k = Osk();
  k.row = 1;  // q
  CHECK(oskPress(k, text, 3, shown) == OSK_CHANGED && text == "q");
  k.row = OSK_KEY_ROW;
  k.col = OSK_SHIFT;
  CHECK(oskPress(k, text, 3, shown) == OSK_CHANGED && k.page == OSK_UPPER);
  k.row = 1;
  k.col = 0;
  oskPress(k, text, 3, shown);
  k.row = OSK_KEY_ROW;
  k.col = OSK_SPACE;
  oskPress(k, text, 3, shown);
  CHECK(text == "qQ ");
  CHECK(oskPress(k, text, 3, shown) == OSK_NOTHING && text == "qQ ");  // no more than its length
  k.col = OSK_SYMBOLS;
  oskPress(k, text, 3, shown);
  CHECK(k.page == OSK_SYMBOL);
  oskPress(k, text, 3, shown);
  CHECK(k.page == OSK_LOWER);
  k.col = OSK_SHOW;
  CHECK(oskPress(k, text, 3, shown) == OSK_CHANGED && shown);
  k.col = OSK_DELETE;
  CHECK(oskPress(k, text, 3, shown) == OSK_CHANGED && text == "qQ");
  k.col = OSK_OK;
  CHECK(oskPress(k, text, 3, shown) == OSK_ACCEPT);
  k.col = OSK_EXIT;  // out at once, the text as it was
  CHECK(oskPress(k, text, 3, shown) == OSK_CANCEL && text == "qQ");
  // back: a character, then out
  CHECK(oskBack(text) == OSK_CHANGED && oskBack(text) == OSK_CHANGED && text.empty() && oskBack(text) == OSK_CANCEL);
}

// The last fault, kept on the card for the web page: its file read back, and counted
static void testFault() {
  std::string path = std::string(SD_ROOT) + "/fault.txt";
  remove(path.c_str());
  FaultInfo f, back;
  CHECK(!faultLoad(back, path));
  f.version = "1.1.3";
  f.elf = "0123456789abcdef";
  f.where = "wifi";
  f.reason = 4;
  f.trace = "core 0, exception 4, at 40081c65 40093739";
  CHECK(faultParse(faultText(f), back) && back.version == "1.1.3" && back.elf == f.elf && back.where == "wifi" &&
        back.reason == 4 && back.trace == f.trace);
  CHECK(faultSave(f, path) && faultLoad(back, path) && back.count == 1);
  f.where = "menu";
  CHECK(faultSave(f, path) && faultLoad(back, path) && back.count == 2 && back.where == "menu");
  CHECK(!faultParse("version=1.1.3\r\nwhere=menu\r\n", back));  // no trace: not a fault
  CHECK(faultParse("# a note\r\ntrace=core 1, exception 2, at 400d1234\r\ncount=7\r\n", back) && back.count == 7 &&
        back.trace == "core 1, exception 2, at 400d1234");
  remove(path.c_str());
}

// The list of known images of the card (/.loader/firmware.db): used when newer than the one built in,
// with only its lines that differ kept. Last of the tests: the list in use stays that of the card.
static void testDbFile() {
  std::string list = read("tools/firmware.db"), first, path = std::string(SD_ROOT) + "/firmware.db";
  for (size_t p = 0; p < list.size();) {  // the first line of an image, as it is built in
    size_t e = list.find('\n', p);
    std::string line = list.substr(p, e - p);
    p = e + 1;
    if (!line.empty() && line[0] != '#') {
      first = line;
      break;
    }
  }
  uint32_t built = dbBuiltInRevision();
  CHECK(!first.empty() && dbRevision() == built && !dbFromCard());
  auto head = [](uint32_t revision, int format = DB_FORMAT) {
    return "# emu-loader-esp32 firmware.db format " + std::to_string(format) + " revision " + std::to_string(revision) +
           "\n# sha256,emulator,... " + std::string(900, '.') + "\n";  // the columns: a long comment
  };
  std::string fresh = std::string(64, 'a') + ",mspx,0.2.alpha,known,web,alpha,20270101,psram+bluetooth,ok\n";
  // 1.4.15 now needing PSRAM: a line the built-in list has otherwise
  std::string changed;
  for (int i = 0; i < dbCount(); ++i)
    if (std::string(dbEntry(i).emulator) == "espectrum" && std::string(dbEntry(i).version) == "1.4.15") {
      char hex[65];
      for (int k = 0; k < 32; ++k) snprintf(hex + k * 2, 3, "%02x", dbEntry(i).sha[k]);
      changed = std::string(hex) + ",espectrum,1.4.15,official,github,release,20260301,psram+db9+rstbutton,ok\n";
      break;
    }
  CHECK(!changed.empty());
  write(path, head(built + 1) + first + "\n" + changed + fresh);
  DbFileInfo info;
  CHECK(dbCheckFile(path, info) && info.revision == built + 1 && info.lines == 3 && info.differ == 2);
  // not newer, another format, broken lines: not used
  write(path, head(built) + fresh);
  CHECK(!dbUseFile(path, info) && info.error == "not newer" && !dbFromCard());
  write(path, head(built + 1, DB_FORMAT + 1) + fresh);
  CHECK(!dbCheckFile(path, info) && info.error.find("format") == 0);
  write(path, head(built + 1) + std::string(300, 'x') + "\n");  // a line of an image that long is not one
  CHECK(!dbCheckFile(path, info) && info.error == "line 3 too long");
  write(path, head(built + 1) + "xyz,mspx,0.2\n");
  CHECK(!dbCheckFile(path, info) && info.error == "line 3 not valid");
  write(path, head(built + 1) + std::string(64, 'b') + ",mspx,0.2,known,web,alpha,,laser,ok\n");
  CHECK(!dbCheckFile(path, info));
  write(path, "sha256,emulator\n" + fresh);
  CHECK(!dbCheckFile(path, info) && info.error == "no header");
  write(path, head(built + 1));
  CHECK(!dbCheckFile(path, info) && info.error == "empty");
  // used: the new image is known, the changed one says what it needs now, the rest as built in
  int before = dbCount();
  write(path, head(built + 1) + first + "\n" + changed + fresh);
  CHECK(dbUseFile(path, info) && dbFromCard() && dbRevision() == built + 1 && dbCount() == before + 1);
  uint8_t sha[32];
  memset(sha, 0xaa, sizeof(sha));
  CHECK(dbFind(sha) && std::string(dbFind(sha)->version) == "0.2.alpha" &&
        dbFind(sha)->needs == (FEATURE_NEEDS_PSRAM | FEATURE_BLUETOOTH));
  HostBoard noPsram;
  noPsram.psramKB = 0;
  CHECK(versionFit("mspx", "0.2", noPsram) == FIT_NO_PSRAM &&
        versionFit("espectrum", "1.4.15", noPsram) == FIT_NO_PSRAM);
  CHECK(!dbUseFile(path, info));  // the same revision again: nothing to do
  dbUseBuiltIn();                 // back to the list built in, and the card list can be used again
  CHECK(!dbFromCard() && dbRevision() == built && dbCount() == before && !dbFind(sha));
  CHECK(dbUseFile(path, info) && dbFromCard());
  remove(path.c_str());
  // what the web installer says of the list it publishes
  DbRemote r;
  std::string hex(64, 'c');
  CHECK(dbRemoteInfo("{\"format\": 1, \"revision\": 2027010101, \"lines\": 158, \"size\": 17000, \"sha256\": \"" + hex +
                         "\"}",
                     r) &&
        r.format == 1 && r.revision == 2027010101u && r.lines == 158 && r.size == 17000 && r.sha256 == hex);
  CHECK(!dbRemoteInfo("{\"format\":1,\"revision\":5}", r) && !dbRemoteInfo("<html>", r));
}

// The heap the code under test takes: tests/run.sh links with -Wl,--wrap for malloc and its family
// (TEST_MEMORY), and new and delete go through them. Each test reports the most it held at once, on
// a PC of 64 bits: more than on the ESP32, but it shows which change made a test take more.
#ifdef TEST_MEMORY
#include <malloc.h>
#include <new>
extern "C" {
void * __real_malloc(size_t);
void * __real_calloc(size_t, size_t);
void * __real_realloc(void *, size_t);
void __real_free(void *);
static long heapNow = 0, heapPeak = 0;
static void * taken(void * p) {
  if (p) heapNow += (long)malloc_usable_size(p);
  if (heapNow > heapPeak) heapPeak = heapNow;
  return p;
}
static void given(void * p) {
  if (p) heapNow -= (long)malloc_usable_size(p);
}
void * __wrap_malloc(size_t n) { return taken(__real_malloc(n)); }
void * __wrap_calloc(size_t n, size_t size) { return taken(__real_calloc(n, size)); }
void * __wrap_realloc(void * p, size_t n) {
  long before = p ? (long)malloc_usable_size(p) : 0;
  void * q = __real_realloc(p, n);
  if (q || !n) heapNow -= before;
  return taken(q);
}
void __wrap_free(void * p) {
  given(p);
  __real_free(p);
}
}
void * operator new(size_t n) {
  void * p = malloc(n ? n : 1);
  if (!p) abort();
  return p;
}
void * operator new[](size_t n) { return operator new(n); }
void operator delete(void * p) noexcept { free(p); }
void operator delete[](void * p) noexcept { free(p); }
void operator delete(void * p, size_t) noexcept { free(p); }
void operator delete[](void * p, size_t) noexcept { free(p); }
static void heapStart() { heapPeak = heapNow; }
static long heapTaken(long start) { return heapPeak - start; }
static long heapHeld() { return heapNow; }
#else
static void heapStart() {}
static long heapTaken(long) { return -1; }
static long heapHeld() { return 0; }
#endif

struct Test {
  const char * name;
  void (*run)();
};

// Runs every test and prints its time, its checks failed and the heap it took; the same table goes, as
// Markdown, to the file named by TEST_REPORT (the job summary in CI).
int main() {
  static const Test tests[] = {
    { "catalog", testCatalog },
    { "config", testConfig },
    { "menu", testMenu },
    { "store", testStore },
    { "flashSync", testFlashSync },
    { "fingerprint", testFingerprint },
    { "zip", testZip },
    { "files", testFiles },
    { "releases", testReleases },
    { "offers", testOffers },
    { "extraEmulators", testExtraEmulators },
    { "logos", testLogos },
    { "nvsRead", testNvsRead },
    { "nvsEdit", testNvsEdit },
    { "sortByDate", testSortByDate },
    { "pads", testPads },
    { "btShare", testBtShare },
    { "sdExplorer", testSdExplorer },
    { "hid", testHid },
    { "textWidths", testTextWidths },
    { "fileFit", testFileFit },
    { "osk", testOsk },
    { "fault", testFault },
    { "dbFile", testDbFile },
  };
  FILE * report = getenv("TEST_REPORT") ? fopen(getenv("TEST_REPORT"), "a") : nullptr;
  if (report) fprintf(report, "### PC tests\n\n| test | result | ms | heap taken (KB) |\n|---|---|--:|--:|\n");
  double total = 0;
  for (auto const & t : tests) {
    struct timespec a, b;
    int before = failures;
    long held = heapHeld();
    heapStart();
    clock_gettime(CLOCK_MONOTONIC, &a);
    t.run();
    clock_gettime(CLOCK_MONOTONIC, &b);
    double ms = (b.tv_sec - a.tv_sec) * 1e3 + (b.tv_nsec - a.tv_nsec) / 1e6;
    long heap = heapTaken(held);
    total += ms;
    char kb[24] = "-";
    if (heap >= 0) snprintf(kb, sizeof kb, "%.1f", heap / 1024.0);
    printf("%-20s %7.1f ms  %8s KB  %s\n", t.name, ms, kb, failures == before ? "ok" : "FAILED");
    if (report) fprintf(report, "| %s | %s | %.1f | %s |\n", t.name, failures == before ? "ok" : "**failed**", ms, kb);
  }
  int count = (int)(sizeof tests / sizeof tests[0]);
  if (report) {
    fprintf(report, "\n%d tests in %.0f ms: %s\n", count, total,
            failures ? "**checks failed**, see the log" : "all passed");
    fclose(report);
  }
  printf(failures ? "%d checks failed\n" : "all tests passed\n", failures);
  return failures != 0;
}
