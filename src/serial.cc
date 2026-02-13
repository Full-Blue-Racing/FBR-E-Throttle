#include <Arduino.h>
#include <freertos/ringbuf.h>

#include "serial.h"

static RingbufHandle_t ringbuf_handle = NULL;

void task_serial_read(void *param) {
  ringbuf_handle = xRingbufferCreate(SERIAL_BUF_LEN, RINGBUF_TYPE_BYTEBUF);
  if (ringbuf_handle == NULL) {
    serial_printf("Failed to create ring buffer\n");
    return;
  }
  
  char serial_buf[SERIAL_BUF_LEN];

  size_t buf_len = 0;
  bool line_too_long = false;
  
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(1));

    while (Serial.available() > 0) {
      size_t bytes_read = Serial.read(&serial_buf[buf_len], 1);

      if (bytes_read < 1) {
        continue;
      }

      if (line_too_long) {
        line_too_long = serial_buf[buf_len] == '\n';
        continue;
      }

      switch (serial_buf[buf_len]) {
        case '\b': // Backspace
        case 127:  // Delete
          buf_len -= 2;
          break;
        case '\n':
          serial_buf[buf_len] = 0;
          if (xRingbufferSend(ringbuf_handle, serial_buf, buf_len, pdMS_TO_TICKS(1000)) != pdTRUE) {
            serial_printf("Failed to send line to ringbuffer\n");
          }
          buf_len = 0;
          continue;
      }

      buf_len += bytes_read;
      if (buf_len + 1 >= sizeof(serial_buf)) {
        line_too_long = true;
        continue;
      }
    }
  }
}

void serial_printf(const char *fmt, ...) {
  char buf[512];
  int bytes_written = 0;

  va_list vargs;
  va_start(vargs, fmt);
  bytes_written = vsprintf(buf, fmt, vargs);
  va_end(vargs);

  if (bytes_written < sizeof(buf)) {
    Serial.write(buf);
  }
}

char *serial_readline(size_t *line_size) {
  return (char *)xRingbufferReceiveUpTo(ringbuf_handle, line_size, pdMS_TO_TICKS(1000), SERIAL_BUF_LEN);
}

void serial_readline_return(char *line) {
  vRingbufferReturnItem(ringbuf_handle, (void *)line);
}
