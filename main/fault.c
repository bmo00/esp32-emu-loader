// Where the loader was when a fault restarted it (a panic, a watchdog): kept in RTC memory by the panic
// handler and written to the log at the next start, as the serial port is rarely connected. The
// addresses are read with addr2line and the .elf of that build.
#include "fault.h"

#include <stdio.h>
#include <string.h>

#include "esp_attr.h"
#include "esp_debug_helpers.h"
#include "esp_private/panic_internal.h"
#include "freertos/FreeRTOS.h"
#include "freertos/xtensa_context.h"
#include "soc/cpu.h"

#define FAULT_MAGIC 0x464C5431u
#define FAULT_FRAMES 32  // 10 were too few: an abort() left out who called it

static RTC_NOINIT_ATTR struct {
  uint32_t magic;
  int32_t core, exception;
  uint32_t count;
  uint32_t pc[FAULT_FRAMES];
} record;

void __real_esp_panic_handler(panic_info_t * info);

// In the place of esp_panic_handler (-Wl,--wrap in CMakeLists.txt), which goes on afterwards
void IRAM_ATTR __wrap_esp_panic_handler(panic_info_t * info) {
  const XtExcFrame * f = (const XtExcFrame *)info->frame;
  record.core = info->core;
  record.exception = info->exception;
  record.count = 0;
  if (f) {
    esp_backtrace_frame_t frame = {
      .pc = (uint32_t)f->pc, .sp = (uint32_t)f->a1, .next_pc = (uint32_t)f->a0, .exc_frame = f
    };
    record.pc[record.count++] = esp_cpu_process_stack_pc(frame.pc);
    while (record.count < FAULT_FRAMES && frame.next_pc != 0 && esp_backtrace_get_next_frame(&frame))
      record.pc[record.count++] = esp_cpu_process_stack_pc(frame.pc);
  }
  record.magic = FAULT_MAGIC;
  __real_esp_panic_handler(info);
}

bool faultReport(char * out, size_t size) {
  if (record.magic != FAULT_MAGIC || record.count > FAULT_FRAMES) return false;
  record.magic = 0;
  int n = snprintf(out, size, "core %d, exception %d, at", (int)record.core, (int)record.exception);
  for (uint32_t i = 0; i < record.count && n > 0 && (size_t)n < size; ++i)
    n += snprintf(out + n, size - n, " %08x", (unsigned)record.pc[i]);
  return true;
}
