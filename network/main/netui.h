// Screens of the network app, on the same layout as the loader (screen.h).
#pragma once
#include <string>
#include <vector>
#include "screen.h"
#include "net_i18n.h"
#include "web.h"
#include "wifi.h"

struct KeyboardChoice { const char * code; const char * name; fabgl::KeyboardLayout const * layout; };
extern const KeyboardChoice KEYBOARDS[];
extern const int KEYBOARD_COUNT;
// layout of loader.ini "keyboard", or the usual one for the language
int keyboardFor(std::string const & code, Lang lang);

class NetUi : public Screen {
public:
  void loadImages() { logo = loadImage("logo"); }
  // main screen; full draws everything, otherwise only the lines that change
  void status(WifiStatus const & w, std::string const & apPassword, std::string const & hostname,
              Activity const & a, bool full);
  void message(NStr s, RGB888 color = WHITE);
  void progress(int percent);  // under a message
  // list of networks: index of the chosen one, CHOOSE_HIDDEN, CHOOSE_OWN, CHOOSE_SCAN or -1 (ESC)
  int chooseNetwork(std::vector<Network> const & list, std::string const & current);
  // one line of text, typed with the keyboard layout chosen with F2 (it may change here)
  bool input(std::string const & title, std::string & value, size_t maxLength, bool secret, int & keyboard);
  enum { CHOOSE_HIDDEN = 1000, CHOOSE_OWN, CHOOSE_SCAN };

private:
  const char * t(NStr s);  // with the key names of the keyboard in use (Screen::keys)
  void frame(std::string const & title);
};
