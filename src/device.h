#pragma once

extern void device_init();
extern void device_task();

extern const struct luaL_Reg *get_device_lib(void);
extern const char *device_str1();
extern const char *device_str2();
extern const char *device_help_txt();
extern const char *device_id();
extern const char *device_version();


