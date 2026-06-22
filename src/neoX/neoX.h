#pragma once


#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include <cstdint>

/* ── I2C ─────────────────────────────────────────────────────────────────── */
#define I2C_PORT     i2c0
#define I2C_SDA_PIN  4
#define I2C_SCL_PIN  5
#define I2C_FREQ_HZ  400000

/* ── Device addresses ────────────────────────────────────────────────────── */
#define ENCODER_ADDR   0x36   // rotary encoder breakout
#define NEOSLIDER_ADDR 0x30   // NeoSlider breakout

/* ── seesaw module bases ─────────────────────────────────────────────────── */
#define SEESAW_STATUS_BASE    0x00
#define SEESAW_GPIO_BASE      0x01
#define SEESAW_ADC_BASE       0x09
#define SEESAW_NEOPIXEL_BASE  0x0E
#define SEESAW_ENCODER_BASE   0x11

/* ── STATUS ──────────────────────────────────────────────────────────────── */
#define SEESAW_STATUS_SWRST   0x7F

/* ── GPIO ────────────────────────────────────────────────────────────────── */
#define SEESAW_GPIO_DIRCLR    0x03
#define SEESAW_GPIO_BULK      0x04
#define SEESAW_GPIO_BULK_SET  0x05
#define SEESAW_GPIO_PULLENSET 0x0B

/* ── NeoPixel ────────────────────────────────────────────────────────────── */
#define SEESAW_NP_PIN    0x01
#define SEESAW_NP_SPEED  0x02
#define SEESAW_NP_BUFLEN 0x03
#define SEESAW_NP_BUF    0x04
#define SEESAW_NP_SHOW   0x05
#define SEESAW_ADC_STATUS 0x00

/* ── Encoder ─────────────────────────────────────────────────────────────── */
#define SEESAW_ENCODER_POS  0x30

/* ── Board pin assignments ───────────────────────────────────────────────── */
#define ENC_NEOPIXEL_PIN   6    // encoder breakout: NeoPixel data
#define ENC_BUTTON_PIN     24   // encoder breakout: push-switch
#define NS_NEOPIXEL_PIN    14   // NeoSlider: NeoPixel data
#define NS_ADC_PIN         18   // NeoSlider: potentiometer ADC channel
#define NS_ADC_CHANNEL_REG 0x19  // empirically determined via register scan

#define NS_NUM_PIXELS      4    // NeoSlider has 4 NeoPixels

/* ── Timing ──────────────────────────────────────────────────────────────── */
#define GPIO_WRITE_DELAY_MS  20   // between INPUT_PULLUP config writes

//------------------------------------------------------------------------


void neopixel_init(uint8_t addr, uint8_t pin, uint8_t num_pixels);
void neopixel_set_pixel(uint8_t addr, uint8_t idx, uint8_t r, uint8_t g, uint8_t b);
void neopixel_show(uint8_t addr);
void neopixel_fill(uint8_t addr, uint8_t num_pixels, uint8_t r, uint8_t g, uint8_t b);
void encoder_button_init(uint8_t addr);
bool encoder_button_pressed(uint8_t addr);
int32_t encoder_read_position(uint8_t addr);
void slider_init(uint8_t addr);
uint16_t neoslider_read_pot(uint8_t addr);
void neoslider_update_vu(uint8_t addr, uint16_t pot);
void colorwheel(uint8_t pos, uint8_t *r, uint8_t *g, uint8_t *b);
