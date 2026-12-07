// Menu logic without hardware: filtering, moving through versions and remembering choices.
#pragma once
#include <string>
#include <vector>

#include "catalog.h"
#include "config.h"

// Indices of the versions shown with a filter, newest first. keep and pinned (version ids) are
// always shown. Empty if nothing else passes the filter.
std::vector<int> visibleVersions(Emulator const & e, Filter filter, std::string const & keep,
                                 std::string const & pinned);

// Current if visible, otherwise the nearest older visible one
int snapVersion(std::vector<int> const & visible, int current);

// Moves through the visible versions; without wrap it stops at both ends
int stepVersion(std::vector<int> const & visible, int current, int delta, bool wrap);

// "<emulator>", "<emulator>/<file name without .bin>" or "<emulator>/<version>", case insensitive.
// version is -1 when only the emulator is given.
bool findVersion(std::vector<Emulator> const & list, std::string const & spec, int & emulator, int & version);

// Last version booted of each emulator, kept on the card
void rememberVersion(std::string const & id);
int rememberedVersion(Emulator const & e);  // -1 if none
