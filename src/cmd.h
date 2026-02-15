#ifndef __CMD_H
#define __CMD_H

#ifdef __cplusplus
extern "C" {
#endif

#include <freertos/ringbuf.h>

#include "control.h"

typedef struct {
  PidParams *pid_params;
  SemaphoreHandle_t params_mutex;
} TaskHandleCommandParams;

void task_handle_command(void *params);

#ifdef __cplusplus
}
#endif

#endif
