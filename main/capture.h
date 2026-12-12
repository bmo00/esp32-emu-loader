// Screenshots: Print Screen (or button Z of a joystick, pad.h) saves the picture on the screen as
// /.loader/screenshots/screen-NNNN.bmp (8 bits, the 64 colours of the screen). It works on any
// screen: a task of its own takes it, then inverts a corner for a moment to show it was taken.
#pragma once
#include <functional>

#include "fabgl.h"

void captureBegin(fabgl::VGAController * vga);  // Screen::begin calls it
// The columns of the view port that hold the picture (the CRT modes have a few more, screen.cpp)
void captureColumns(int first, int count);
// Around the card access, for the WiFi mode (it shares the card with its web server)
void captureLock(std::function<void()> lock, std::function<void()> unlock);
// From any task; one at a time. from: what asked for it, for the log ("DB9 joystick 1, code 0x4b"),
// copied
void captureRequest(const char * from);
// Waits for a screenshot being taken to end, and takes no more: before the picture stops (a restart)
void captureEnd();
