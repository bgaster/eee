#include "tusb.h"
extern "C" {
#include "serial.h"
}

#include "hardware/i2c.h"

#include "config.h"
#include "device.h"
#include "neoX/neoX.h"

// -- Device addresses -------------------------------------------------------
#define ENCODER_ADDR   0x36   // rotary encoder breakout
#define NEOSLIDER_ADDR 0x30   // NeoSlider breakout

// -- seesaw module bases ----------------------------------------------------
#define SEESAW_STATUS_BASE    0x00
#define SEESAW_GPIO_BASE      0x01
#define SEESAW_ADC_BASE       0x09
#define SEESAW_NEOPIXEL_BASE  0x0E
#define SEESAW_ENCODER_BASE   0x11

// -- STATUS -----------------------------------------------------------------
#define SEESAW_STATUS_SWRST   0x7F

// -- GPIO -------------------------------------------------------------------
#define SEESAW_GPIO_DIRCLR    0x03
#define SEESAW_GPIO_BULK      0x04
#define SEESAW_GPIO_BULK_SET  0x05
#define SEESAW_GPIO_PULLENSET 0x0B

// -- NeoPixel ----------------------------------------------------------------
#define SEESAW_NP_PIN    0x01
#define SEESAW_NP_SPEED  0x02
#define SEESAW_NP_BUFLEN 0x03
#define SEESAW_NP_BUF    0x04
#define SEESAW_NP_SHOW   0x05
#define SEESAW_ADC_STATUS 0x00

// -- Encoder ----------------------------------------------------------------- 
#define SEESAW_ENCODER_POS  0x30

// -- Board pin assignments --------------------------------------------------
#define ENC_NEOPIXEL_PIN   6    // encoder breakout: NeoPixel data
#define ENC_BUTTON_PIN     24   // encoder breakout: push-switch
#define NS_NEOPIXEL_PIN    14   // NeoSlider: NeoPixel data
#define NS_ADC_PIN         18   // NeoSlider: potentiometer ADC channel
#define NS_ADC_CHANNEL_REG 0x19  // empirically determined via register scan

#define NS_NUM_PIXELS      4    // NeoSlider has 4 NeoPixels

// -- Timing ----------------------------------------------------------------- 
#define GPIO_WRITE_DELAY_MS  20   // between INPUT_PULLUP config writes

//----------------------------------------------------------------------------

extern uint8_t mode;

extern const struct luaL_Reg *get_device_lib(void);

// ---------------------------------------------------------------------------
// Device info strings
// ---------------------------------------------------------------------------

static const char *device_help_str =
    "-- --- .-. .--. ....\n"
    "  encoder_init(addr)\n"
    "  encoder_colour(addr, r, g, b)\n"
    "  encoder_read(addr)\n"
    "  encoder_pressed(addr)\n"
    "  slider_init(addr)\n"
    "  slider_read(addr)\n"
    "  slider_colour(addr, idx, r, g, b)\n"
    "  i2c_version(addr)\n"
    "  i2c_scanner()\n"
    "  sleep_ms(ms)\n"
    "  set_led(onoff)\n";

const char *device_help_txt() { return device_help_str; }

const char *device_id()       { return "controller"; }
const char *device_str1()     { return "eci"; }
const char *device_str2()     { return (mode == 0) ? "eee" : "not supported"; }
const char *device_version()  { return DEVICE_VERSION; }

void device_init() {
  // Initialize I2C hardware peripheral at 100 kHz
  i2c_init(I2C_PORT, I2C_FREQ_HZ);

  gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
  gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);

  gpio_pull_up(I2C_SDA_PIN);
  gpio_pull_up(I2C_SCL_PIN);
}

void device_task() {
  tud_cdc_n_write_flush(0);
}
