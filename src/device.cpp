#include "config.h"
#include "device.h"
#include "tusb.h"

extern uint8_t mode;


extern const struct luaL_Reg *get_device_lib(void);

// ---------------------------------------------------------------------------
// Device info strings
// ---------------------------------------------------------------------------

static const char *device_help_str =
    "eee\n"
    "  set_led(onoff)\n";

const char *device_help_txt() { return device_help_str; }

const char *device_id()       { return "controller"; }
const char *device_str1()     { return "eci"; }
const char *device_str2()     { return (mode == 0) ? "eee" : "not supported"; }
const char *device_version()  { return DEVICE_VERSION; }

void device_init() {

}

void device_task() {
  tud_cdc_n_write_flush(0);
}
