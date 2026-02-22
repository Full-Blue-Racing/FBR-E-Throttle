#include <Arduino.h>

#include <TMC5160.h>
#include <TMC5160_registers.h>

#include "serial.h"
#include "pins.h"
#include "control.h"

typedef struct {
  float integral;
  float previous_err;
  float previous_derivative;
  float previous_saturated_command;
  float previous_command;
} PidState;

float clamp(float v, float min, float max) {
  float min_clamped = v < min ? min : v;
  return v > max ? max : min_clamped;
}

const uint32_t DEFAULT_F_CLK = 12000000;

int32_t thrsSpeedToTstep(float thrsSpeed) { return thrsSpeed != 0.0 ? (int32_t)constrain((float)DEFAULT_F_CLK / (thrsSpeed * 256.0), 0, 1048575) : 0; }

float pid_step(const PidParams *params, PidState *state, float measurement, float desired_output, float delta_time) {
  float err = desired_output - measurement;

  state->integral += delta_time * (params->k_i * err
    + params->k_aw * (state->previous_saturated_command - state->previous_command));

  float filtered_derivative = (err - state->previous_err + params->k_t * state->previous_derivative)
    / (delta_time + params->k_t);

  state->previous_err = err;
  state->previous_derivative = filtered_derivative;

  float command = params->k_p * err + state->integral + params->k_d * filtered_derivative;

  float saturated_command = clamp(command, params->min, params->max);

  saturated_command = clamp(saturated_command, state->previous_saturated_command - params->max_rate * delta_time, state->previous_saturated_command + params->max_rate * delta_time);

  state->previous_saturated_command = saturated_command;

  return saturated_command;
}

void task_motor_control(void *params) {
  TaskMotorControlParams *task_params = (TaskMotorControlParams *)params;
  PidParams *pid_params = task_params->pid_params;
  
  SPI.begin();

  serial_printf("Configuring TMC5160...\n");
  TMC5160::PowerStageParameters power_stage_params;
  TMC5160::MotorParameters motor_params;

  motor_params.globalScaler = 255;
  motor_params.irun = 18;
  motor_params.ihold = 12;

  TMC5160_SPI motor = TMC5160_SPI(SPI_CS);
  motor.begin(power_stage_params, motor_params, TMC5160::NORMAL_MOTOR_DIRECTION);

  // uint32_t mres_mask = 0b1111 << 24;
  uint32_t vhighfs = 0b1 << 18;
  uint32_t chop_conf = motor.readRegister(TMC5160_Reg::CHOPCONF);
  chop_conf &= ~vhighfs;
  chop_conf |= 1 << 18;
  motor.writeRegister(TMC5160_Reg::CHOPCONF, chop_conf);

  motor.setModeChangeSpeeds(00.0f, 000.0f, 500.0f);
  // motor.writeRegister(TMC5160_Reg::TPWMTHRS, min(0xFFFFF, thrsSpeedToTstep(20.0f))); // 20 bits
	// motor.writeRegister(TMC5160_Reg::TCOOLTHRS, min(0xFFFFF, thrsSpeedToTstep(coolThrs)));
	// motor.writeRegister(TMC5160_Reg::THIGH, min(0xFFFFF, thrsSpeedToTstep(550.0f)));

  motor.writeRegister(TMC5160_Reg::RAMPMODE, TMC5160::VELOCITY_MODE);
  motor.setAcceleration(1000);
  motor.setAccelerations(1000.0f, 750.0f, 000.0f, 500.0f);

  vTaskDelay(500);

  serial_printf("Starting TMC5160...\n");

  PidState pid_state = {
    
  };

  TickType_t last_wake_time = xTaskGetTickCount();
  TickType_t last_run_time = xTaskGetTickCount();

  float velocity = 600.0f;
  float to_set_velocity = 600.0f;
  bool zeroing = false;

  for (;;) {
    vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(2));
    xSemaphoreTake(task_params->params_mutex, pdMS_TO_TICKS(1000));

    uint32_t now = xTaskGetTickCount();
    uint32_t delta_ticks = now - last_run_time;
    float delta_time = (float)(pdTICKS_TO_MS(delta_ticks)) / 1000.0f;

    uint16_t raw_apps = analogRead(PEDAL_PIN);

    float measurement = 100.0f; // Calculated from TPPS output
    float desired_output = 200.0f; // Calculated from APPS output

    float pid_out = pid_step(pid_params, &pid_state, measurement, desired_output, delta_time);

    float params_vel = pid_params->max_rate;
    velocity = velocity > 0 ? params_vel : -params_vel;
    xSemaphoreGive(task_params->params_mutex);

    if (motor.isTargetVelocityReached()) {
      if (zeroing) {
        velocity *= -1.0f;
        to_set_velocity = velocity;
        zeroing = false;
      } else {
        to_set_velocity = 0.0f;
        zeroing = true;
        vTaskDelay(pdMS_TO_TICKS(2000));
      }
    }

    // velocity *= -1.0f;

    // Set speed and direction
    uint32_t gconf = motor.readRegister(TMC5160_Reg::GCONF);

    // Reset and set direction
    const uint32_t DIR_MASK = 1 << 4;
    gconf &= ~DIR_MASK;
    gconf |= velocity < 0.0 ? DIR_MASK : 0;
    motor.writeRegister(TMC5160_Reg::GCONF, gconf);

    motor.setMaxSpeed(abs(to_set_velocity));
  }
}
