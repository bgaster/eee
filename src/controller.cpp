#include "pico/stdlib.h"
#include "pico/multicore.h"
#include "config.h"
#include "device.h"
// #include "bsp/board.h"
#include "tusb.h"
#include "eee.h"

extern "C" {
#include "flash.h"
}

#ifndef LED_DELAY_MS
#define LED_DELAY_MS 250
#endif

// USB descriptor selector — read by tud_descriptor_device_cb() in usb_descriptors.cpp
//   0 = eee descriptor (CDC+MIDI, used for eee/REPL mode)
//   1 = X descriptor  (CDC SERIAL, monome VID/PID)
uint8_t g_controller_mode = 0;

// Current device mode — also read by device.cpp
//   0 = eee (Lua scripting)
//   1 = serial protocol (not yet supported)
uint8_t mode = 0;

// Core 1: lockout victim for safe flash operations from core 0.
// lfs_erase/lfs_prog in fs.c call multicore_lockout_start_blocking(),
// which requires the other core to have registered a lockout handler.
static void core1_entry() {
  multicore_lockout_victim_init();
  multicore_fifo_push_blocking(1); // signal core 0 that handler is ready
  while (true) tight_loop_contents();
}

void setup() {
  arch_init();
}

int main() {
  setup();

  // flash_init() must be the very first call — it locates the FS partition
  // and reads/writes the mode byte.
  flash_init();

  bool run_script = true;

  device_init();

  g_controller_mode = mode;

  tud_init(BOARD_TUD_RHPORT);

  // Give USB time to stabilize
  sleep_ms(500);
  for (int i = 0; i < 500; i++) {
      tud_task();
      sleep_ms(1);
  }

  // Start core 1 as a multicore lockout victim before any LFS flash
  // operations (lfs_format, lfs_prog, lfs_erase). Core 1 does nothing
  // else; we wait for it to signal that its lockout handler is registered.
  multicore_launch_core1(core1_entry);
  multicore_fifo_pop_blocking(); // wait until core 1 handler is ready

  // mode == 0, then eee Lua script mode
  if (mode == 0) {
    eee_loop(run_script);
  }
  else {
    // current no other modes supported
    while (1) {}
  }

    // while (true) {
    //     pico_set_led(true);
    //     sleep_ms(LED_DELAY_MS);
    //     pico_set_led(false);
    //     sleep_ms(LED_DELAY_MS);
    // }
}
