#include "bts760_motor.h"
#include "motor_shell.h"

void app_main(void)
{
    bts760_motor_init();
    bts760_motor_start_task();
    motor_shell_start_task();
}
