#include <Arduino.h>
#include <freertos/ringbuf.h>

#include "serial.h"
#include "cmd.h"

bool parse_command(PidParams *pid_state, char *command) {
  switch (*command) {
    case 'K': {// Constant
      command++;

      const char *constant_name;
      float *constant;

      switch (*command) {
        case 'p':
          constant = &pid_state->k_p;
          constant_name = "k_p";
          break;
        case 'i':
          constant = &pid_state->k_i;
          constant_name = "k_i";
          break;
        case 'd':
          constant = &pid_state->k_d;
          constant_name = "k_d";
          break;
        case 'a':
          constant = &pid_state->k_aw;
          constant_name = "k_aw";
          break;
        case 't':
          constant = &pid_state->k_t;
          constant_name = "k_t";
          break;
        case '+':
          constant = &pid_state->max;
          constant_name = "max";
          break;
        case '-':
          constant = &pid_state->min;
          constant_name = "min";
          break;
        case '=':
          constant = &pid_state->max_rate;
          constant_name = "max_rate";
          break;
        default:
          serial_printf("Unknown constant: %c\n", *command);
          return false;
      }

      command++;
      while (isspace(*command)) {
        command++;
      }

      int op = *command;

      command++;
      while (isspace(*command)) {
        command++;
      }

      char *endptr;
      float arg = strtof(command, &endptr);

      if (command == endptr) {
        serial_printf("Argument not valid float\n");
        return false;
      }

      printf("constant = %u\n", (uint32_t)constant);

      switch (op) {
        case '+': *constant += arg; break;
        case '-': *constant -= arg; break;
        case '=': *constant = arg; break;
        default:
          serial_printf("Invalid operator %c\n", op);
          return false;
      }
      serial_printf("%s = %f\n", constant_name, *constant);

    } break;
    case '?':
      serial_printf(
        "Current state:\n"
        "k_p      = %f\n"
        "k_i      = %f\n"
        "k_d      = %f\n"
        "k_aw     = %f\n"
        "k_t      = %f\n"
        "min      = %f\n"
        "max      = %f\n"
        "max_rate = %f\n",
        pid_state->k_p, pid_state->k_i, pid_state->k_d,
        pid_state->k_aw, pid_state->k_t,
        pid_state->min, pid_state->max, pid_state->max_rate
      );
      break;
    default:
      serial_printf("Unknown command\n");
      return false;
  }

  return true;
}

void task_handle_command(void *params) {
  TaskHandleCommandParams *task_params = (TaskHandleCommandParams *)params;
  PidParams *pid_params = task_params->pid_params;

  for (;;) {
    size_t line_size;
    char *line = serial_readline(&line_size);

    if (line != NULL) {
      Serial.write("Received command: ");
      Serial.write(line, line_size);
      Serial.write("\n");

      char *command = line;

      // Go to the first non space character
      while (isspace(*command)) {
        command++;
      }

      xSemaphoreTake(task_params->params_mutex, pdMS_TO_TICKS(1000));
      parse_command(pid_params, command);
      xSemaphoreGive(task_params->params_mutex);

      serial_readline_return(line);
    }
  }
}

