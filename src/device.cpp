#include "config.h"
#include "device.h"
#include "tusb.h"
extern "C" {
#include "serial.h"
}

#include "hardware/i2c.h"


#define QWIIC_I2C i2c0
#define QWIIC_SDA 4
#define QWIIC_SCL 5
#define I2C_FREQ_HZ     400000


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
  // Initialize I2C hardware peripheral at 100 kHz
    i2c_init(QWIIC_I2C, I2C_FREQ_HZ);

    gpio_set_function(QWIIC_SDA, GPIO_FUNC_I2C);
    gpio_set_function(QWIIC_SCL, GPIO_FUNC_I2C);

    gpio_pull_up(QWIIC_SDA);
    gpio_pull_up(QWIIC_SCL);
}

void device_task() {
  tud_cdc_n_write_flush(0);
}
