#include <Arduino.h>
#include <freertos/ringbuf.h>

#include <TMC5160.h>
#include <TMC5160_registers.h>

#include <ACAN_ESP32.h>

#include "serial.h"
#include "cmd.h"
#include "control.h"
#include "pins.h"

PidParams pid_params = {
  .k_p = 0.0f,
  .k_i = 0.0f,
  .k_d = 0.0f,
  .k_aw = 0.0f,
  .k_t = 0.0f,
  .min = 0.0f,
  .max = 0.0f,
  .max_rate = 10.0f,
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
  
  ACAN_ESP32_Settings settings(250 * 1000);
  settings.mRequestedCANMode = ACAN_ESP32_Settings::LoopBackMode;
  settings.mTxPin = GPIO_NUM_12;
  settings.mRxPin = GPIO_NUM_13;

  uint32_t error_code = ACAN_ESP32::can.begin(settings);
  if (error_code != 0) {
    serial_printf("Error: %X\n", error_code);
  }
}

uint32_t date = millis();
uint32_t sent_frame_count = 0;
uint32_t received_frame_count = 0;

void loop() {
  int raw_apps = analogRead(PEDAL_PIN);
  serial_printf("Pedal: %i\n", raw_apps);

  delay(50);

  CANMessage frame;
  frame.id = received_frame_count;

  if (date < millis()) {
    date += 1000;

    serial_printf("Sent: %u\n", sent_frame_count);
    serial_printf("Received: %u\n", received_frame_count);

    if (ACAN_ESP32::can.tryToSend(frame)) {
      sent_frame_count += 1;
    }
  }

  while (ACAN_ESP32::can.receive(frame)) {
    serial_printf("Frame id: %u\n", frame.id);
    received_frame_count += 1;
  }
}
