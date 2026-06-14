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
#include "serial.h"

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

static const luaL_Reg device_lib[] = {
    {"blink_led",  l_blink_led},
    {"set_led",  l_set_led},
    {NULL, NULL}
};

const luaL_Reg *get_device_lib(void) {
    return device_lib;
}
