#ifndef _CONTROL_H
#define _CONTROL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "Arduino.h"

typedef struct {
  float k_p;
  float k_i;
  float k_d;
  float k_aw;
  float k_t;
  float min;
  float max;
  float max_rate;
} PidParams;

typedef struct {
  PidParams *pid_params;
  SemaphoreHandle_t params_mutex;
} TaskMotorControlParams;

void task_motor_control(void *params);

#ifdef __cplusplus
}
#endif

#endif
