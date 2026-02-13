#include <Arduino.h>
#include <freertos/ringbuf.h>

#include "serial.h"
#include "cmd.h"

static PidState pid_state = {
  .Kp = 0.0f,
  .Ki = 0.0f,
  .Kd = 0.0f,
};

void setup() {
  // Setup serial and wait for it to be available
  Serial.begin(115200);
  while (!Serial) {}

  serial_printf("Current state:\nKp = %f\nKi = %f\nKd = %f\n", pid_state.Kp, pid_state.Ki, pid_state.Kd);

  // Setup tasks
  xTaskCreate(task_serial_read, "Serial Non-Blocking Read", 4096, NULL, 1, NULL);
  xTaskCreate(task_handle_command, "Command Handling", 4096, &pid_state, 1, NULL);
}

void loop() {}
