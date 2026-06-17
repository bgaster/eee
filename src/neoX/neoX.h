#pragma once

#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include <cstdint>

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
#define SEESAW_GPIO_DIRCLR         0x03   // set pin as INPUT  ← was missing
#define SEESAW_GPIO_BULK           0x04   // read all GPIO pins
#define SEESAW_GPIO_BULK_SET       0x05   // drive pins high
#define SEESAW_GPIO_PULLENSET      0x0B   // enable internal pull-up
                                          //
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
/* Button is on seesaw pin 24. Bit 24 in the big-endian 32-bit GPIO mask:
 * (1 << 24) = 0x01000000 → bytes {0x01, 0x00, 0x00, 0x00}             */
#define BUTTON_SEESAW_PIN   24
#define BUTTON_BYTE_INDEX 3  // MSB byte (holds bits 31-24)
#define BUTTON_MASK_B0      0x01   // buf[0] bit 0 in digitalReadBulk()
#define NEOPIXEL_PIN    6   // seesaw pin where the NeoPixel data line sits

void neopixel_init(uint8_t seesaw_addr);
void neopixel_set_color(uint8_t seesaw_addr, uint8_t r, uint8_t g, uint8_t b);
int32_t encoder_read_position(uint8_t seesaw_addr);
void colorwheel(uint8_t pos, uint8_t *r, uint8_t *g, uint8_t *b);

void neopixel_init(uint8_t seesaw_addr);
void neobutton_init(uint8_t seesaw_addr);
bool encoder_button_pressed(uint8_t seesaw_addr);
