#include <Arduino.h>
#include <freertos/ringbuf.h>

#include "serial.h"
#include "cmd.h"

bool parse_command(PidState *pid_state, char *command) {
  printf("constants = %u %u %u\n", (uint32_t)&pid_state->Kp, (uint32_t)&pid_state->Ki, (uint32_t)&pid_state->Kd);

  switch (*command) {
    case 'K': {// Constant
      command++;

      const char *constant_name;
      float *constant;

      switch (*command) {
        case 'p':
          constant = &pid_state->Kp;
          constant_name = "Kp";
          break;
        case 'i':
          constant = &pid_state->Ki;
          constant_name = "Ki";
          break;
        case 'd':
          constant = &pid_state->Kd;
          constant_name = "Kd";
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
      serial_printf("Current state:\nKp = %f\nKi = %f\nKd = %f\n", pid_state->Kp, pid_state->Ki, pid_state->Kd);
      break;
    default:
      serial_printf("Unknown command\n");
      return false;
  }

  return true;
}

void task_handle_command(void *params) {
  PidState *pid_state = (PidState *)params;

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

      parse_command(pid_state, command);

      serial_readline_return(line);
    }
  }
}

