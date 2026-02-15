#include <Arduino.h>
#include <freertos/ringbuf.h>

#include <TMC5160.h>
#include <TMC5160_registers.h>

#include "serial.h"
#include "cmd.h"
#include "control.h"

PidParams pid_params = {
  .k_p = 0.0f,
  .k_i = 0.0f,
  .k_d = 0.0f,
  .k_aw = 0.0f,
  .k_t = 0.0f,
  .min = 0.0f,
  .max = 0.0f,
  .max_rate = 500.0f,
};

TaskHandleCommandParams handle_command_params = { 0 };
TaskMotorControlParams motor_control_params = { 0 };

SemaphoreHandle_t params_mutex;

void setup() {
  // Setup serial and wait for it to be available
  Serial.begin(115200);
  while (!Serial) {}

  params_mutex = xSemaphoreCreateMutex();
  if (params_mutex == NULL) {
    serial_printf("Failed to create mutex");
  }

  handle_command_params.pid_params = &pid_params;
  handle_command_params.params_mutex = params_mutex;

  motor_control_params.pid_params = &pid_params;
  motor_control_params.params_mutex = params_mutex;

  // Setup tasks
  xTaskCreate(task_serial_read, "Serial Non-Blocking Read", 4096, NULL, 1, NULL);
  xTaskCreate(task_handle_command, "Command Handling", 4096, &handle_command_params, 1, NULL);
  xTaskCreate(task_motor_control, "Motor Control", 4096, &motor_control_params, 1, NULL);
}

void loop() { }
