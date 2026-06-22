// #include "Adafruit_seesaw/Adafruit_I2CDevice.h"
// #include "Adafruit_seesaw/Adafruit_seesaw.h"
// #include "Adafruit_seesaw/seesaw_neopixel.h"

/*
 * * (seesaw pin 6) to a colour derived from the encoder position.
 *
 * Hardware (Pico 2 W default I2C0 pins):
 *   Pico GP4  → SDA
 *   Pico GP5  → SCL
 *   Pico 3V3  → VIN
 *   Pico GND  → GND
 *
 * Breakout default I2C address: 0x36
 * NeoPixel is on seesaw GPIO pin 6.
 * Button    is on seesaw GPIO pin 24 (active-low, internal pull-up enabled).
 *
 * seesaw register map used here:
 *   Module base  | Function reg | Purpose
 *   -------------|--------------|-----------------------------
 *   0x00 (STATUS)| 0x7F         | Software reset
 *   0x01 (GPIO)  | 0x0B         | PULLENSET (enable pull-up)
 *   0x01 (GPIO)  | 0x05         | BULK_SET  (set pin high for pull-up)
 *   0x01 (GPIO)  | 0x04         | BULK      (read GPIO state)
 *   0x0E (NEOPIXEL)| 0x01       | PIN  – set NeoPixel output pin
 *   0x0E (NEOPIXEL)| 0x02       | SPEED – 800 kHz
 *   0x0E (NEOPIXEL)| 0x03       | BUF_LENGTH – number of bytes (3 for 1 RGB pixel)
 *   0x0E (NEOPIXEL)| 0x04       | BUF  – pixel data (offset 2 bytes + GRB bytes)
 *   0x0E (NEOPIXEL)| 0x05       | SHOW – latch data to LED
 *   0x11 (ENCODER)| 0x30        | Position (int32, big-endian)
 *   0x11 (ENCODER)| 0x40        | Delta    (int32, big-endian) — read to clear
 */

#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"

#ifdef LUA_USE_C89
#undef LUA_USE_C89
#endif

extern "C" {
#include "lua.h"
#include "lauxlib.h"
#include "serial.h"
}

#include "config.h"
#include "device.h"
#include "neoX/neoX.h"

//----------------------------------------------------------------------------------

static int l_blink_led(lua_State *l) {
    (void)l;
    GPIO_PUT(LED_PIN, true);  // light LED2  when in eee mode
    sleep_ms(250);
    GPIO_PUT(LED_PIN, false);  // light LED2  when in eee mode
    sleep_ms(250);

    return 0;
}

static int l_set_led(lua_State *l) {
    int v = (int)lua_tointeger(l, 1);
    GPIO_PUT(LED_PIN, v);  // light LED2  when in eee mode
    return 0;
}

static int l_encoder_init(lua_State *l) {
  uint8_t addr = (uint8_t)lua_tointeger(l, 1);
  encoder_button_init(addr);
  neopixel_init(addr, ENC_NEOPIXEL_PIN, 1);
  neopixel_fill(addr, 1, 0, 0, 0);

  return 0;
}

static int l_encoder_colour(lua_State *l) {
  uint8_t addr = (uint8_t)lua_tointeger(l, 1);
  uint8_t r = (uint8_t)lua_tointeger(l, 2);
  uint8_t g = (uint8_t)lua_tointeger(l, 3);
  uint8_t b = (uint8_t)lua_tointeger(l, 4);
  neopixel_set_pixel(addr, 0, r, g, b);
  neopixel_show(addr);
  // neopixel_set_color(addr, r, g, b);
  // sleep_ms(50);

  return 0;
}

static int l_encoder_read(lua_State *l) {
  uint8_t addr = (uint8_t)lua_tointeger(l, 1);
  int32_t v = encoder_read_position(addr);
  lua_pushinteger(l, (lua_Integer)v);
  return 1;
}

static int l_encoder_button_pressed(lua_State *l) {
  uint8_t addr = (uint8_t)lua_tointeger(l, 1);
  bool b = encoder_button_pressed(addr);
  lua_pushboolean(l, b);
  return 1;
}

static int l_slider_init(lua_State *l) {
  uint8_t addr = (uint8_t)lua_tointeger(l, 1);
  neopixel_init(addr, NS_NEOPIXEL_PIN, NS_NUM_PIXELS);
  neopixel_fill(addr, NS_NUM_PIXELS, 0, 0, 0);
  slider_init(addr);
  return 0;
}

static int l_slider_read(lua_State *l) {
  uint8_t addr = (uint8_t)lua_tointeger(l, 1);
  uint16_t v = neoslider_read_pot(addr);
  lua_pushinteger(l, (lua_Integer)v);
  return 1;
}

static int l_slider_colour(lua_State *l) {
  uint8_t addr = (uint8_t)lua_tointeger(l, 1);
  uint8_t idx = (uint8_t)lua_tointeger(l, 2);
  uint8_t r = (uint8_t)lua_tointeger(l, 3);
  uint8_t g = (uint8_t)lua_tointeger(l, 4);
  uint8_t b = (uint8_t)lua_tointeger(l, 5);
  neopixel_set_pixel(addr, idx, r, g, b);
  neopixel_show(addr);

  return 0;
}



static int l_version(lua_State *l) {
  uint8_t addr = (uint8_t)lua_tointeger(l, 1);
// --- STEP 1: READ HARDWARE ID WITH PICO-SDK RELAXATION ---
    uint8_t id_req[2] = { 0x00, 0x01 };

    // Send the write command and FORCE a stop bit down the wire (nostop = false)
    i2c_write_blocking(I2C_PORT, addr, id_req, 2, false);

    // CRITICAL: Give the internal ATtiny software state machine time to clear its interrupt
    // and copy the internal Hardware ID variable into its I2C hardware buffer.
    sleep_ms(2);

    uint8_t hardware_id = 0;
    // Perform a completely fresh read transaction
    i2c_read_blocking(I2C_PORT, addr, &hardware_id, 1, false);


    // --- STEP 2: READ FIRMWARE VERSION WITH PICO-SDK RELAXATION ---
    uint8_t version_req[2] = { 0x00, 0x02 };
    i2c_write_blocking(I2C_PORT, addr, version_req, 2, false);

    // Give it another 2ms relaxation window
    sleep_ms(2);

    uint8_t version_buf[4] = {0};
    i2c_read_blocking(I2C_PORT, addr, version_buf, 4, false);

    uint32_t version = ((uint32_t)version_buf[0] << 24) |
                       ((uint32_t)version_buf[1] << 16) |
                       ((uint32_t)version_buf[2] << 8)  |
                       version_buf[3];

    serial("=========================================\n");
    serial("Adjusted Hardware ID: 0x%02X\n", hardware_id);
    serial("Adjusted Version:     0x%08X\n", version);
    serial("=========================================\n");

    return 0;
}

static int l_scanner(lua_State *l) {
  serial("=========================================\n");
    serial("        QWIIC HARDWARE BUS SCANNER       \n");
    serial("=========================================\n");
    serial("     0  1  2  3  4  5  6  7  8  9  A  B  C  D  E  F\n");

    for (int addr = 0; addr < 128; addr++) {
        if (addr % 16 == 0) {
            serial("%02X: ", addr);
        }

        // Skip reserved addresses
        if ((addr & 0x78) == 0 || (addr & 0x78) == 0x78) {
            serial(" . ");
            continue;
        }

        // Perform a quick single-byte read operation
        uint8_t rx_byte;
        int result = i2c_read_blocking(I2C_PORT, addr, &rx_byte, 1, false);

        if (result >= 0) {
            serial("%02X ", addr); // Found a responding device!
        } else {
            serial(" . "); // No response
        }

        if ((addr + 1) % 16 == 0) {
            serial("\n");
        }

        sleep_ms(10); // Quick rest between iterations
    }

    serial("=========================================\n");
    serial("Scan complete.\n");

  return 0;
}

static int l_sleep_ms(lua_State *l) {
  uint32_t ms = (uint32_t)lua_tointeger(l, 1);
  sleep_ms(ms);
  return 0;
}

static const luaL_Reg device_lib[] = {
    {"blink_led",  l_blink_led},
    {"set_led",  l_set_led},
    {"encoder_init",  l_encoder_init},
    {"encoder_colour",  l_encoder_colour},
    {"encoder_read",  l_encoder_read},
    {"encoder_pressed",  l_encoder_button_pressed},
    {"slider_init",  l_slider_init},
    {"slider_read",  l_slider_read},
    {"slider_colour",  l_slider_colour},
    {"i2c_version",  l_version},
    {"i2c_scanner",  l_scanner},
    {"sleep_ms",  l_sleep_ms},
    {NULL, NULL}
};

const luaL_Reg *get_device_lib(void) {
    return device_lib;
}
