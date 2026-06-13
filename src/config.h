#include <stdint.h>
#include <stdlib.h>
#include "pico/stdlib.h"

#ifdef CYW43_WL_GPIO_LED_PIN
#include "pico/cyw43_arch.h"
#endif

#define DEVICE_VERSION "v100000"

#define TEST 0 // SET TO 1 for testing

#undef I2C_SDA
#undef I2C_SCL

#define PICO2_W 1

#define I2C_BUS i2c1
#define I2C_SDA 26
#define I2C_SCL 27
#if defined(PICO_DEFAULT_LED_PIN)
#define LED_PIN PICO_DEFAULT_LED_PIN  //  LED1
#define GPIO_PUT gpio_put
#define arch_init() ({ })
#elif defined(CYW43_WL_GPIO_LED_PIN)
#define LED_PIN CYW43_WL_GPIO_LED_PIN
#define GPIO_PUT cyw43_arch_gpio_put
#define arch_init() ({ int rc = cyw43_arch_init(); hard_assert(rc == PICO_OK); })
#endif

// DEFAULT FOR PICO
#ifndef I2C_SDA
#define I2C_SDA 26
#endif
#ifndef I2C_SCL
#define I2C_SCL 27
#endif

static const char* deviceID = "eci";


