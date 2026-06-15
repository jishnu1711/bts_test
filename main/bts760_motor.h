#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    int pwm_percent;        // -100 to 100. Sign controls direction.
    bool enabled;
    uint32_t revision;
} bts760_motor_t;

void bts760_motor_init(void);
void bts760_motor_start_task(void);
void bts760_motor_set_pwm(int pwm_percent);
void bts760_motor_stop(void);
bts760_motor_t bts760_motor_get(void);
