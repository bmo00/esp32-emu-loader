// The last fault of the loader, recorded by the panic handler (fault.c)
#pragma once
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif
// Writes where the loader was when a fault restarted it ("core 0, exception 2, at 400d1234 ..."), once;
// false when there is none
bool faultReport(char * out, size_t size);
#ifdef __cplusplus
}
#endif
