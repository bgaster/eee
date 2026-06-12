#include "eee.h"
#include "pico/stdlib.h"
#include "config.h"
#include "flash.h"
#include "pico/stdlib.h"
#include "tusb.h"

static bool reset = false;

void eee_loop(bool run_script) {
  while (1) {
    tud_task();
    // tud_cdc_n_write_flush(0);

    GPIO_PUT(LED_PIN, true);  // light LED2  when in iii mode
    sleep_ms(250);
    GPIO_PUT(LED_PIN, false);  // light LED2  when in iii mode
    sleep_ms(250);

    if (reset) {
      reset = false;
    }
  }

}

void eee_reset() {
  reset = true;
}
