#include "eee.h"
#include "repl.h"
#include "vm.h"
#include "midi.h"
#include <device.h>
#include "pico/stdlib.h"
#include "config.h"
#include "flash.h"
extern "C" {
#include "fs.h"
#include "serial.h"
}
#include "pico/stdlib.h"
#include "tusb.h"

static bool reset = false;

void eee_loop(bool run_script) {
  // must come after flash_init()
  fs_init();
  // !!! LFS fails to mount without this arbitrary delay;
  // !!! would be nice to know why / make it programmatic
  sleep_ms(50);
  fs_mount();

  vm_init(run_script);

  serial_set_rx_callback(repl_handle_bytes);
  midi_set_rx_callback(vm_handle_midi);

  while (1) {
    tud_task();

    midi_task();
    serial_task();
    device_task();

    vm_handle_tick();

    if (reset) {
      reset = false;
    }
  }
}

void eee_reset() {
  reset = true;
}
