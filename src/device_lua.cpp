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

/* ── I2C bus & pins ──────────────────────────────────────────────────────── */
#define I2C_PORT        i2c0
#define I2C_SDA_PIN     4
#define I2C_SCL_PIN     5
#define I2C_FREQ_HZ     400000

/* ── seesaw device address ───────────────────────────────────────────────── */
#define SEESAW_ADDR     0x36

/* ── seesaw module bases ─────────────────────────────────────────────────── */
#define SEESAW_STATUS_BASE      0x00
#define SEESAW_GPIO_BASE        0x01
#define SEESAW_NEOPIXEL_BASE    0x0E
#define SEESAW_ENCODER_BASE     0x11

/* ── STATUS function registers ───────────────────────────────────────────── */
#define SEESAW_STATUS_SWRST     0x7F

/* ── GPIO function registers ─────────────────────────────────────────────── */
#define SEESAW_GPIO_BULK        0x04   // read GPIO state
#define SEESAW_GPIO_BULK_SET    0x05   // set pins high
#define SEESAW_GPIO_PULLENSET   0x0B   // enable internal pull-ups

/* ── NeoPixel function registers ─────────────────────────────────────────── */
#define SEESAW_NEOPIXEL_PIN         0x01
#define SEESAW_NEOPIXEL_SPEED       0x02
#define SEESAW_NEOPIXEL_BUF_LENGTH  0x03
#define SEESAW_NEOPIXEL_BUF         0x04
#define SEESAW_NEOPIXEL_SHOW        0x05

/* ── ENCODER function registers ──────────────────────────────────────────── */
#define SEESAW_ENCODER_POSITION     0x30
#define SEESAW_ENCODER_DELTA        0x40

/* ── Board pin assignments ───────────────────────────────────────────────── */
#define NEOPIXEL_PIN    6   // seesaw pin where the NeoPixel data line sits
#define BUTTON_PIN      24  // seesaw pin for the encoder push-switch

//-----------------------------------------------------------------------------

static void seesaw_write(uint8_t mod, uint8_t reg, const uint8_t *data, size_t len) {
    uint8_t buf[32];
    buf[0] = mod;
    buf[1] = reg;
    size_t total = 2;
    if (len > 0 && data != NULL) {
        if (len > 30) len = 30;
        memcpy(buf + 2, data, len);
        total += len;
    }
    i2c_write_blocking(I2C_PORT, SEESAW_ADDR, buf, total, false);
}
 
static void seesaw_read(uint8_t mod, uint8_t reg, uint8_t *out, size_t len) {
    uint8_t addr[2] = {mod, reg};
    i2c_write_blocking(I2C_PORT, SEESAW_ADDR, addr, 2, true);
    sleep_us(500);
    i2c_read_blocking(I2C_PORT, SEESAW_ADDR, out, len, false);
}

//----------------------------------------------------------------------------------

static void seesaw_reset(void) {
    uint8_t rst = 0xFF;
    seesaw_write(SEESAW_STATUS_BASE, SEESAW_STATUS_SWRST, &rst, 1);
    sleep_ms(500);
}
 
static void seesaw_button_init(void) {
    uint8_t mask[4] = {0x01, 0x00, 0x00, 0x00}; // bit 24, big-endian
    seesaw_write(SEESAW_GPIO_BASE, SEESAW_GPIO_PULLENSET, mask, 4);
    sleep_ms(10);
    seesaw_write(SEESAW_GPIO_BASE, SEESAW_GPIO_BULK_SET, mask, 4);
    sleep_ms(10);
}
 
static bool seesaw_button_read(void) {
    uint8_t bulk[4];
    seesaw_read(SEESAW_GPIO_BASE, SEESAW_GPIO_BULK, bulk, 4);
    return !(bulk[0] & 0x01); // active-low
}

static void neopixel_init(void) {
    /* 1. SPEED: 0x01 = 800 kHz (is800KHz=true → write8 sends 1) */
    uint8_t speed = 0x01;
    seesaw_write(SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_SPEED, &speed, 1);
    sleep_ms(5);
 
    /* 2. BUF_LENGTH: 3 bytes for 1 RGB pixel, BIG-ENDIAN {hi, lo}
     *    numBytes=3 → buf = {3>>8, 3&0xFF} = {0x00, 0x03}            */
    uint8_t buf_len[2] = {0x00, 0x03};
    seesaw_write(SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_BUF_LENGTH, buf_len, 2);
    sleep_ms(5);
 
    /* 3. PIN */
    uint8_t pin = NEOPIXEL_PIN;
    seesaw_write(SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_PIN, &pin, 1);
    sleep_ms(5);
}
 
static void neopixel_set_color(uint8_t r, uint8_t g, uint8_t b) {
    /* BUF: [offset_hi=0, offset_lo=0, G, R, B] (NEO_GRB order) */
    uint8_t payload[5] = {0x00, 0x00, g, r, b};
    seesaw_write(SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_BUF, payload, 5);
    sleep_ms(1);
 
    /* SHOW: no payload */
    seesaw_write(SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_SHOW, NULL, 0);
    sleep_ms(1);
}

static int32_t encoder_read_position(void) {
    uint8_t raw[4];
    seesaw_read(SEESAW_ENCODER_BASE, SEESAW_ENCODER_POSITION, raw, 4);
    int32_t pos = (int32_t)(((uint32_t)raw[0] << 24) | ((uint32_t)raw[1] << 16) |
                            ((uint32_t)raw[2] <<  8) |  (uint32_t)raw[3]);
    return -pos; // negate: CW = positive
}
 
/**
 * Convert a 0-255 hue wheel position to RGB.
 * 3-segment hue cycle: Red→Green→Blue→Red.
 */
static void colorwheel(uint8_t pos, uint8_t *r, uint8_t *g, uint8_t *b) {
    if (pos < 85) {
        *r = 255 - pos * 3;
        *g = pos * 3;
        *b = 0;
    } else if (pos < 170) {
        pos -= 85;
        *r = 0;
        *g = 255 - pos * 3;
        *b = pos * 3;
    } else {
        pos -= 170;
        *r = pos * 3;
        *g = 0;
        *b = 255 - pos * 3;
    }
}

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
  // i2c_init(I2C_PORT, I2C_FREQ_HZ);
  // gpio_set_function(I2C_SDA_PIN, GPIO_FUNC_I2C);
  // gpio_set_function(I2C_SCL_PIN, GPIO_FUNC_I2C);
  // gpio_pull_up(I2C_SDA_PIN);
  // gpio_pull_up(I2C_SCL_PIN);
  //
  seesaw_reset();
 
  serial("-- init: configuring button and neopixel\r\n");
  seesaw_button_init();
  neopixel_init();

  return 0;
}

static int l_encoder_colour(lua_State *l) {
  uint8_t r = (uint8_t)lua_tointeger(l, 1);
  uint8_t g = (uint8_t)lua_tointeger(l, 2);
  uint8_t b = (uint8_t)lua_tointeger(l, 3);
  /* Start with the LED off */
  neopixel_set_color(r, g, b);
  sleep_ms(50);

  return 0;
}

static int l_version(lua_State *l) {
// --- STEP 1: READ HARDWARE ID WITH PICO-SDK RELAXATION ---
    uint8_t id_req[2] = { 0x00, 0x01 };

    // Send the write command and FORCE a stop bit down the wire (nostop = false)
    i2c_write_blocking(I2C_PORT, SEESAW_ADDR, id_req, 2, false);

    // CRITICAL: Give the internal ATtiny software state machine time to clear its interrupt
    // and copy the internal Hardware ID variable into its I2C hardware buffer.
    sleep_ms(2);

    uint8_t hardware_id = 0;
    // Perform a completely fresh read transaction
    i2c_read_blocking(I2C_PORT, SEESAW_ADDR, &hardware_id, 1, false);


    // --- STEP 2: READ FIRMWARE VERSION WITH PICO-SDK RELAXATION ---
    uint8_t version_req[2] = { 0x00, 0x02 };
    i2c_write_blocking(I2C_PORT, SEESAW_ADDR, version_req, 2, false);

    // Give it another 2ms relaxation window
    sleep_ms(2);

    uint8_t version_buf[4] = {0};
    i2c_read_blocking(I2C_PORT, SEESAW_ADDR, version_buf, 4, false);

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

static const luaL_Reg device_lib[] = {
    {"blink_led",  l_blink_led},
    {"set_led",  l_set_led},
    {"encoder_init",  l_encoder_init},
    {"encoder_colour",  l_encoder_colour},
    {"version",  l_version},
    {"scanner",  l_scanner},
    {NULL, NULL}
};

const luaL_Reg *get_device_lib(void) {
    return device_lib;
}
