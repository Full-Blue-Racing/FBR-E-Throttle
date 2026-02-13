#ifndef _SERIAL_H
#define _SERIAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <freertos/ringbuf.h>
#include <stddef.h>

const size_t SERIAL_BUF_LEN = 2048;

void task_serial_read(void *ringbuf_handle);

char *serial_readline(size_t *out);
void serial_readline_return(char *line);

void serial_printf(const char *fmt, ...)
  __attribute__((format(printf, 1, 2)));

#ifdef __cplusplus
}
#endif

#endif
