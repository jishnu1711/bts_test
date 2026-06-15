# Motor Shell Commands

The motor shell runs over the ESP32-C3 USB Serial/JTAG console. Connect to the board's native USB port, then open the ESP-IDF monitor. You should see:

```text
motor>
```

Type a command and press Enter.

## PWM Command

### `pwm <percent>`

Sets the motor PWM from `-100` to `100`.

The sign controls direction:

```text
positive PWM = R_EN and L_EN high, RPWM gets duty, LPWM is 0
negative PWM = R_EN and L_EN high, LPWM gets duty, RPWM is 0
zero PWM     = R_EN and L_EN low, RPWM and LPWM are both 0
```

The absolute value controls duty cycle:

```text
pwm 25   = 25% duty in the positive direction
pwm -60  = 60% duty in the negative direction
pwm 0    = stop
```

Examples:

```text
motor> pwm 40
motor> pwm -70
motor> pwm 0
```

## Utility Commands

### `stop`

Stops the motor.

```text
motor> stop
```

### `status`

Prints the current motor command struct.

```text
motor> status
pwm=-70 enabled=1 revision=3
```

## Typical Use

```text
motor> pwm 30
motor> status
motor> pwm -50
motor> stop
```

## GPIO Defaults

The default GPIOs are defined at the top of `main/bts760_motor.c`.

```c
#define MOTOR_RPWM_GPIO GPIO_NUM_18
#define MOTOR_LPWM_GPIO GPIO_NUM_19
#define MOTOR_REN_GPIO GPIO_NUM_21
#define MOTOR_LEN_GPIO GPIO_NUM_22
```

Change these defines to match your wiring.
