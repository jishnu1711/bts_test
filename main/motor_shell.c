#include "motor_shell.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bts760_motor.h"
#include "driver/usb_serial_jtag.h"
#include "driver/usb_serial_jtag_vfs.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "microrl.h"
#include "sdkconfig.h"

static const char *TAG = "motor_shell";
static microrl_t rl;

static void shell_print(const char *text)
{
    fputs(text, stdout);
    fflush(stdout);
}

static void print_help(void)
{
    puts("Commands:");
    puts("  pwm <percent>      set pwm -100..100, sign controls direction");
    puts("  stop");
    puts("  status");
}

static void print_status(void)
{
    bts760_motor_t m = bts760_motor_get();

    printf("pwm=%d enabled=%d revision=%" PRIu32 "\n",
           m.pwm_percent,
           m.enabled,
           m.revision);
}

static int shell_execute(int argc, const char * const *argv)
{
    if (strcmp(argv[0], "pwm") == 0 && argc == 2) {
        int pwm = atoi(argv[1]);
        bts760_motor_set_pwm(pwm);
        bts760_motor_t m = bts760_motor_get();
        ESP_LOGI(TAG, "cmd pwm=%d", m.pwm_percent);
        puts("ok");
    } else if (strcmp(argv[0], "stop") == 0) {
        bts760_motor_stop();
        ESP_LOGI(TAG, "cmd stop");
        puts("ok");
    } else if (strcmp(argv[0], "status") == 0) {
        print_status();
    } else {
        ESP_LOGW(TAG, "unknown or invalid command");
        print_help();
    }

    return 0;
}

static void configure_usb_console(void)
{
    usb_serial_jtag_driver_config_t config = USB_SERIAL_JTAG_DRIVER_CONFIG_DEFAULT();

    if (!usb_serial_jtag_is_driver_installed()) {
        usb_serial_jtag_driver_install(&config);
    }

    usb_serial_jtag_vfs_set_rx_line_endings(ESP_LINE_ENDINGS_CR);
    usb_serial_jtag_vfs_set_tx_line_endings(ESP_LINE_ENDINGS_CRLF);
    usb_serial_jtag_vfs_use_driver();

    ESP_LOGI(TAG, "USB Serial/JTAG shell ready");
}

static void shell_task(void *arg)
{
    (void)arg;

    configure_usb_console();

    microrl_init(&rl, shell_print);
    microrl_set_prompt(&rl, "motor> ");
    microrl_set_execute_callback(&rl, shell_execute);

    print_help();
    microrl_print_prompt(&rl);

    while (true) {
        int ch = getchar();

        if (ch == EOF) {
            vTaskDelay(pdMS_TO_TICKS(10));
        } else {
            microrl_insert_char(&rl, ch);
        }
    }
}

void motor_shell_start_task(void)
{
    xTaskCreate(shell_task, "motor_shell", 3072, NULL, 5, NULL);
}
