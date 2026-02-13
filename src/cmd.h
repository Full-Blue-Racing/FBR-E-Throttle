#ifndef __CMD_H
#define __CMD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <freertos/ringbuf.h>

typedef struct {
  float Kp, Ki, Kd;
} PidState;

typedef struct {
  PidState *pid_state;
  RingbufHandle_t ringbuf_handle;
} TaskHandleCommandParams;

void task_handle_command(void *params);

#ifdef __cplusplus
}
#endif

#endif
