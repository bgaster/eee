#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"

extern "C" {
#include "serial.h"
}

#include <string.h>
#include "neoX/neoX.h"

/* ═══════════════════════════════════════════════════════════════════════════
 * Low-level seesaw I2C — address-parameterised so both devices share helpers
 * ═══════════════════════════════════════════════════════════════════════════ */
 
static void seesaw_write(uint8_t addr, uint8_t mod, uint8_t reg,
                          const uint8_t *data, size_t len) {
    uint8_t buf[32];
    buf[0] = mod;
    buf[1] = reg;
    size_t total = 2;
    if (len > 0 && data != NULL) {
        if (len > 30) len = 30;
        memcpy(buf + 2, data, len);
        total += len;
    }
    i2c_write_blocking(I2C_PORT, addr, buf, total, false);
}
 
static void seesaw_read(uint8_t addr, uint8_t mod, uint8_t reg,
                         uint8_t *out, size_t len) {
    uint8_t hdr[2] = {mod, reg};
    i2c_write_blocking(I2C_PORT, addr, hdr, 2, true);
    sleep_us(500);   // required turnaround; ADC needs ≥500 µs per datasheet
    i2c_read_blocking(I2C_PORT, addr, out, len, false);
}
 
/* ═══════════════════════════════════════════════════════════════════════════
 * Reset helper (works for any seesaw device)
 * ═══════════════════════════════════════════════════════════════════════════ */
 
static void seesaw_reset(uint8_t addr) {
    uint8_t rst = 0xFF;
    seesaw_write(addr, SEESAW_STATUS_BASE, SEESAW_STATUS_SWRST, &rst, 1);
    sleep_ms(500);
}
 
/* ═══════════════════════════════════════════════════════════════════════════
 * NeoPixel helpers — shared by both devices
 *
 * neopixel_init():      SPEED → BUF_LENGTH → PIN  (order from official lib)
 * neopixel_set_pixel(): writes one pixel into the BUF at byte offset idx*3
 * neopixel_show():      latches all pending BUF writes to LEDs
 *
 * BUF_LENGTH is BIG-ENDIAN {hi, lo}. For n pixels: n*3 bytes.
 * BUF write: {offset_hi, offset_lo, G, R, B}  (GRB wire order, NEO_GRB)
 * ═══════════════════════════════════════════════════════════════════════════ */

void neopixel_init(uint8_t addr, uint8_t pin, uint8_t num_pixels) {
    uint8_t speed = 0x01;   // 800 kHz
    seesaw_write(addr, SEESAW_NEOPIXEL_BASE, SEESAW_NP_SPEED, &speed, 1);
    sleep_ms(5);

    uint16_t nbytes = (uint16_t)num_pixels * 3;
    uint8_t buf_len[2] = {(uint8_t)(nbytes >> 8), (uint8_t)(nbytes & 0xFF)};
    seesaw_write(addr, SEESAW_NEOPIXEL_BASE, SEESAW_NP_BUFLEN, buf_len, 2);
    sleep_ms(5);

    seesaw_write(addr, SEESAW_NEOPIXEL_BASE, SEESAW_NP_PIN, &pin, 1);
    sleep_ms(5);
}

/* Write one pixel (index 0-based) into the seesaw NeoPixel buffer.
 * Call neopixel_show() after all pixels are written to latch them. */
void neopixel_set_pixel(uint8_t addr, uint8_t idx, uint8_t r, uint8_t g, uint8_t b) {
    uint16_t offset = (uint16_t)idx * 3;
    uint8_t payload[5] = {
        (uint8_t)(offset >> 8),
        (uint8_t)(offset & 0xFF),
        g, r, b   // GRB wire order (NEO_GRB)
    };
    seesaw_write(addr, SEESAW_NEOPIXEL_BASE, SEESAW_NP_BUF, payload, 5);
    sleep_ms(1);
}

void neopixel_show(uint8_t addr) {
    seesaw_write(addr, SEESAW_NEOPIXEL_BASE, SEESAW_NP_SHOW, NULL, 0);
    sleep_ms(1);
}

/* Set all pixels on a device to the same colour and latch. */
void neopixel_fill(uint8_t addr, uint8_t num_pixels, uint8_t r, uint8_t g, uint8_t b) {
    for (uint8_t i = 0; i < num_pixels; i++) {
        neopixel_set_pixel(addr, i, r, g, b);
    }
    neopixel_show(addr);
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Rotary encoder breakout — button
 * ═══════════════════════════════════════════════════════════════════════════ */

void encoder_button_init(uint8_t addr) {
    /* Pin 24 → bit 24 of big-endian 32-bit mask = {0x01,0x00,0x00,0x00} */
    uint8_t mask[4] = {0x01, 0x00, 0x00, 0x00};
    seesaw_write(addr, SEESAW_GPIO_BASE, SEESAW_GPIO_DIRCLR,    mask, 4);
    sleep_ms(GPIO_WRITE_DELAY_MS);
    seesaw_write(addr, SEESAW_GPIO_BASE, SEESAW_GPIO_PULLENSET, mask, 4);
    sleep_ms(GPIO_WRITE_DELAY_MS);
    seesaw_write(addr, SEESAW_GPIO_BASE, SEESAW_GPIO_BULK_SET,  mask, 4);
    sleep_ms(GPIO_WRITE_DELAY_MS);
}

bool encoder_button_pressed(uint8_t addr) {
    uint8_t buf[4];
    seesaw_read(addr, SEESAW_GPIO_BASE, SEESAW_GPIO_BULK, buf, 4);
    uint32_t bulk = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16) |
                    ((uint32_t)buf[2] <<  8) |  (uint32_t)buf[3];
    return (bulk & (1ul << ENC_BUTTON_PIN)) == 0;  // active-low
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Rotary encoder breakout — position
 * ═══════════════════════════════════════════════════════════════════════════ */

int32_t encoder_read_position(uint8_t addr) {
    uint8_t raw[4];
    seesaw_read(addr, SEESAW_ENCODER_BASE, SEESAW_ENCODER_POS, raw, 4);
    int32_t pos = (int32_t)(((uint32_t)raw[0] << 24) | ((uint32_t)raw[1] << 16) |
                            ((uint32_t)raw[2] <<  8) |  (uint32_t)raw[3]);
    return -pos;  // negate: CW = positive
}

/* ═══════════════════════════════════════════════════════════════════════════
 * NeoSlider — potentiometer
 *
 * ADC base: 0x09. Function register = channel number (pin 18 = 0x12).
 * Returns 10-bit value as big-endian uint16 (0 = fully left, 1023 = right).
 * Requires ≥500 µs turnaround — already handled by seesaw_read().
 * ═══════════════════════════════════════════════════════════════════════════ */

void slider_init(uint8_t addr) {
  uint8_t adc_enable = 0x01;
  seesaw_write(addr, SEESAW_ADC_BASE, SEESAW_ADC_STATUS, &adc_enable, 1);
}

uint16_t neoslider_read_pot(uint8_t addr) {
    uint8_t raw[2];
    seesaw_read(addr, SEESAW_ADC_BASE, NS_ADC_CHANNEL_REG, raw, 2);
    return ((uint16_t)raw[0] << 8) | raw[1];   // big-endian uint16, 0–1023
}


/* ═══════════════════════════════════════════════════════════════════════════
 * NeoSlider — VU-meter display
 *
 * Lights 0–4 pixels proportional to pot value (0–1023).
 * Colour grades: green → yellow → orange → red from left to right,
 * matching a classic audio level meter feel.
 * ═══════════════════════════════════════════════════════════════════════════ */

static const uint8_t VU_R[4] = {  0,  80, 200, 255};
static const uint8_t VU_G[4] = {200, 200,  80,   0};
static const uint8_t VU_B[4] = {  0,   0,   0,   0};

void neoslider_update_vu(uint8_t addr, uint16_t pot) {
    /* pot is 0–1023; divide into 4 equal bands of 256 (last band 255–1023) */
    uint8_t lit = (uint8_t)((pot * NS_NUM_PIXELS) / 1024);  // 0–4 pixels on
    for (uint8_t i = 0; i < NS_NUM_PIXELS; i++) {
        if (i < lit) {
            neopixel_set_pixel(addr, i, VU_R[i], VU_G[i], VU_B[i]);
        } else {
            neopixel_set_pixel(addr, i, 0, 0, 0);
        }
    }
    neopixel_show(addr);
}

/* ═══════════════════════════════════════════════════════════════════════════
 * Colour wheel (encoder hue)
 * ═══════════════════════════════════════════════════════════════════════════ */

void colorwheel(uint8_t pos, uint8_t *r, uint8_t *g, uint8_t *b) {
    if (pos < 85) {
        *r = 255 - pos * 3; *g = pos * 3;       *b = 0;
    } else if (pos < 170) {
        pos -= 85;
        *r = 0;             *g = 255 - pos * 3; *b = pos * 3;
    } else {
        pos -= 170;
        *r = pos * 3;       *g = 0;             *b = 255 - pos * 3;
    }
}
