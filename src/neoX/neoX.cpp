#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"

extern "C" {
#include "serial.h"
}

#include <string.h>
#include "neoX/neoX.h"

#define SEESAW_GPIO_DIRCLR_BULK    0x03   // set pin(s) as input
#define SEESAW_GPIO_WRITE_DELAY_MS  20

//--------------------------------------------------------------------------------
// internal functions

static void seesaw_write(uint8_t seesaw_addr, uint8_t mod, uint8_t reg, const uint8_t *data, size_t len) {
    uint8_t buf[32];
    buf[0] = mod;
    buf[1] = reg;
    size_t total = 2;
    if (len > 0 && data != NULL) {
        if (len > 30) len = 30;
        memcpy(buf + 2, data, len);
        total += len;
    }
    i2c_write_blocking(I2C_PORT, seesaw_addr, buf, total, false);
}

static void seesaw_read(uint8_t seesaw_addr, uint8_t mod, uint8_t reg, uint8_t *out, size_t len) {
    uint8_t addr[2] = {mod, reg};
    i2c_write_blocking(I2C_PORT, seesaw_addr, addr, 2, true);
    sleep_us(500);
    i2c_read_blocking(I2C_PORT, seesaw_addr, out, len, false);
}

static void seesaw_reset(uint8_t seesaw_addr) {
    uint8_t rst = 0xFF;
    seesaw_write(seesaw_addr, SEESAW_STATUS_BASE, SEESAW_STATUS_SWRST, &rst, 1);
    sleep_ms(500);
}

// static void seesaw_button_init(uint8_t seesaw_addr) {
//    uint8_t mask[4] = {0x01, 0x00, 0x00, 0x00};
//
//     seesaw_write(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_DIRCLR,    mask, 4); // INPUT
//     sleep_ms(10);
//     seesaw_write(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_PULLENSET, mask, 4); // pull-up on
//     sleep_ms(10);
//     seesaw_write(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_BULK_SET,  mask, 4); // pull line high
//     sleep_ms(10);
//
//     // uint8_t mask[4] = {0x01, 0x00, 0x00, 0x00}; // bit 24, big-endian
//     // seesaw_write(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_PULLENSET, mask, 4);
//     // sleep_ms(10);
//     // seesaw_write(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_BULK_SET, mask, 4);
//     // sleep_ms(10);
// }

static void seesaw_button_init(uint8_t seesaw_addr) {
    /* (1<<24) big-endian = {0x01, 0x00, 0x00, 0x00} */
    uint8_t mask[4] = {0x01, 0x00, 0x00, 0x00};
 
    seesaw_write(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_DIRCLR_BULK, mask, 4);
    sleep_ms(SEESAW_GPIO_WRITE_DELAY_MS);
 
    seesaw_write(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_PULLENSET, mask, 4);
    sleep_ms(SEESAW_GPIO_WRITE_DELAY_MS);
 
    seesaw_write(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_BULK_SET, mask, 4);
    sleep_ms(SEESAW_GPIO_WRITE_DELAY_MS);   /* settle before first read */
}

// static bool seesaw_button_read(uint8_t seesaw_addr) {
//     uint8_t bulk[4];
//     seesaw_read(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_BULK, bulk, 4);
//     return !(bulk[0] & 0x01); // active-low
// }

/**
 * Read raw 32-bit GPIO bulk value. Useful for diagnostics.
 * Bit 24 = seesaw pin 24 (button). High = not pressed, Low = pressed.
 */
static uint32_t seesaw_gpio_bulk_raw(uint8_t seesaw_addr) {
    uint8_t buf[4];
    seesaw_read(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_BULK, buf, 4);
    return ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) |
           ((uint32_t)buf[2] <<  8) |  (uint32_t)buf[3];
}

/**
 * Returns true when the button IS pressed (active-low: bit 24 = 0).
 */
static bool seesaw_button_read(uint8_t seesaw_addr) {
    uint32_t bulk = seesaw_gpio_bulk_raw(seesaw_addr);
    return (bulk & (1ul << 24)) == 0;
}

//------------------------------------------------------------------------
// seesaw functions

// void neobutton_init(uint8_t seesaw_addr) {
//   seesaw_reset(seesaw_addr);
//   // serial("-- init: configuring button and neopixel\r\n");
//   seesaw_button_init(seesaw_addr);
//   neopixel_init(seesaw_addr);
// }

void neobutton_init(uint8_t seesaw_addr) {
    // 1. Reset the entire chip first
    seesaw_reset(seesaw_addr);
    sleep_ms(100); // Give it a moment to stabilize after reset

    // 2. Initialize the NeoPixel parameters
    neopixel_init(seesaw_addr);

    // 3. Initialize the Button GPIO pull-ups LAST so they are never cleared
    seesaw_button_init(seesaw_addr);
}

//------------------------------------------------------------------------
// neopixel functions

void neopixel_init(uint8_t seesaw_addr) {
    /* 1. SPEED: 0x01 = 800 kHz (is800KHz=true → write8 sends 1) */
    uint8_t speed = 0x01;
    seesaw_write(seesaw_addr, SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_SPEED, &speed, 1);
    sleep_ms(5);

    /* 2. BUF_LENGTH: 3 bytes for 1 RGB pixel, BIG-ENDIAN {hi, lo}
     *    numBytes=3 → buf = {3>>8, 3&0xFF} = {0x00, 0x03}            */
    uint8_t buf_len[2] = {0x00, 0x03};
    seesaw_write(seesaw_addr, SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_BUF_LENGTH, buf_len, 2);
    sleep_ms(5);

    /* 3. PIN */
    uint8_t pin = NEOPIXEL_PIN;
    seesaw_write(seesaw_addr, SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_PIN, &pin, 1);
    sleep_ms(5);
}

void neopixel_set_color(uint8_t seesaw_addr, uint8_t r, uint8_t g, uint8_t b) {
    /* BUF: [offset_hi=0, offset_lo=0, G, R, B] (NEO_GRB order) */
    uint8_t payload[5] = {0x00, 0x00, g, r, b};
    seesaw_write(seesaw_addr, SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_BUF, payload, 5);
    sleep_ms(1);

    /* SHOW: no payload */
    seesaw_write(seesaw_addr, SEESAW_NEOPIXEL_BASE, SEESAW_NEOPIXEL_SHOW, NULL, 0);
    sleep_ms(1);
}

int32_t encoder_read_position(uint8_t seesaw_addr) {
    uint8_t raw[4];
    seesaw_read(seesaw_addr, SEESAW_ENCODER_BASE, SEESAW_ENCODER_POSITION, raw, 4);
    int32_t pos = (int32_t)(((uint32_t)raw[0] << 24) | ((uint32_t)raw[1] << 16) |
                            ((uint32_t)raw[2] <<  8) |  (uint32_t)raw[3]);
    return -pos; // negate: CW = positive
}

// bool encoder_button_pressed(uint8_t seesaw_addr) {
//     uint8_t bulk[4];
//     seesaw_read(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_BULK, bulk, 4);
//     bool pin_high = (bulk[0] & BUTTON_MASK_B0) != 0;
//     return !pin_high; // active-low: low = pressed
// }

bool encoder_button_pressed(uint8_t seesaw_addr) {
    // uint8_t bulk[4] = {0};
    // seesaw_read(seesaw_addr, SEESAW_GPIO_BASE, SEESAW_GPIO_BULK, bulk, 4);
 
    // Isolate the exact byte (index 0) and check the exact bit (0x01)
  uint32_t raw = seesaw_gpio_bulk_raw(seesaw_addr);
  bool pin_high = (int)((raw & (1ul << 24)) == 0); 

  return !pin_high; // active-low: 0 = pressed (returns true)
}

/**
 * Convert a 0-255 hue wheel position to RGB.
 * 3-segment hue cycle: Red→Green→Blue→Red.
 */
void colorwheel(uint8_t pos, uint8_t *r, uint8_t *g, uint8_t *b) {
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



