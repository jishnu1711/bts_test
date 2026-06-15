idf_component_register(
    SRCS
        "bts_test.c"
        "bts760_motor.c"
        "motor_shell.c"
    INCLUDE_DIRS "."
    REQUIRES
        esp_driver_gpio
        esp_driver_ledc
        esp_driver_usb_serial_jtag
        microrl
)
