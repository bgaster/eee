#include "repl.h"

#include "hardware/watchdog.h"
#include "pico/bootrom.h"

extern "C" {
#include "fs.h"
#include "serial.h"
}
#include "vm.h"

//------------------------------------------------
//--- constants and state

//--- input buffers
#define SCRIPT_BUFFER_SIZE 32767
// #define SCRIPT_BUFFER_SIZE 16383
//  extra byte for null terminator
//static char script_buf[SCRIPT_BUFFER_SIZE + 1];
static char *script_buf;
static uint32_t script_rx_pos = 0;
static char filename[256] = "init.lua";

#define LINE_BUFFER_SIZE 512
static char line_buf[LINE_BUFFER_SIZE + 1];
static uint32_t line_buf_pos = 0;

//--- other state
bool in_rx_script = false;

//------------------------------------------------
//---- static helper functions

static void reset_script_rx() {
  script_rx_pos = 0;
  in_rx_script = false;
}

//------------------------------------------------
//--- external functions

void repl_init() {

}

bool handle_command(char cmd) {
  switch (cmd) {
    default:
    serial("-- unknown command\r\n");
    return false;
  }

  return true;
}

void repl_handle_byte(uint8_t b) {
  if (b == '\n' || b == '\r') {
    // if (b == '\n') {
    if (line_buf[0] == '^' && line_buf[1] == '^') {
      char c = line_buf[2];
      if (c >= 97 && c <= 122) {
        // convert lowercase to uppercase ascii
        c -= 32;
      }
      if (!handle_command(c)) {
        serial("-- unknown command\r\n");
      }
      line_buf[2] = 0;
    } else {
      // not a command
      if (in_rx_script) {
        // add line to script buffer
        if (script_rx_pos + line_buf_pos < (SCRIPT_BUFFER_SIZE - 1)) {
          memcpy(script_buf + script_rx_pos, line_buf, line_buf_pos);
          script_buf[script_rx_pos + line_buf_pos] = '\n';
          script_rx_pos += line_buf_pos + 1;
        } else {
          serial("-- script buffer full!\r\n");
          reset_script_rx();
        }
      } else {
        // compile and execute the line as lua source, printing any errors
        line_buf[line_buf_pos] = '\0';
        vm_run_buffer(line_buf);
      }
    }
    line_buf_pos = 0;
    // ECHO
    // printf("\r\n");
    return;
  }

  // ECHO
  // non-line-ending characters
  //serial("%c", b);
  if (line_buf_pos < LINE_BUFFER_SIZE) {
    line_buf[line_buf_pos++] = b;
  } else {
    line_buf_pos = 0;
  }
}

void repl_handle_bytes(uint8_t *data, uint32_t len) {
  if (len < 1)
    return;

  for (unsigned int i = 0; i < len; i++) {
    repl_handle_byte(data[i]);
  }
}
