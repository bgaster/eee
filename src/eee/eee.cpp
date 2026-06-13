#include "eee.h"
#include "repl.h"
#include "vm.h"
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

  while (1) {
    tud_task();

    serial_task();
    device_task();

    vm_handle_tick();
    // GPIO_PUT(LED_PIN, true);  // light LED2  when in eee mode
    // sleep_ms(250);
    // GPIO_PUT(LED_PIN, false);  // light LED2  when in eee mode
    // sleep_ms(250);
    // serial("%s[%d]", "hello from board\n", count);

    if (reset) {
      reset = false;
    }
  }
}

void eee_reset() {
  reset = true;
}
