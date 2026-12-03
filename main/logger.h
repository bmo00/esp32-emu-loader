// Messages for diagnosis: always on the serial port, and in /loader.log when log=1 in loader.ini.
#pragma once

void logToCard(bool enabled);
void logf_(const char * format, ...) __attribute__((format(printf, 1, 2)));
#define LOG(...) logf_(__VA_ARGS__)
