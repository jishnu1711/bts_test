#include "bts760_motor.h"

#include <inttypes.h>

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#define MOTOR_RPWM_GPIO GPIO_NUM_6
#define MOTOR_LPWM_GPIO GPIO_NUM_7
#define MOTOR_REN_GPIO GPIO_NUM_15
#define MOTOR_LEN_GPIO GPIO_NUM_16

#define MOTOR_PWM_FREQ_HZ 20000
#define MOTOR_PWM_RES LEDC_TIMER_10_BIT
#define MOTOR_PWM_MAX ((1U << MOTOR_PWM_RES) - 1U)

#define MOTOR_RPWM_CHANNEL LEDC_CHANNEL_0
#define MOTOR_LPWM_CHANNEL LEDC_CHANNEL_1

#define MOTOR_TASK_DELAY_MS 20

static const char *TAG = "bts760_motor";

static bts760_motor_t motor;
static SemaphoreHandle_t motor_lock;

static int clamp_pwm(int pwm)
{
    if (pwm > 100) {
        return 100;
    }
    if (pwm < -100) {
        return -100;
    }
    return pwm;
}

static bts760_motor_t motor_copy(void)
{
    bts760_motor_t copy;

    xSemaphoreTake(motor_lock, portMAX_DELAY);
    copy = motor;
    xSemaphoreGive(motor_lock);

    return copy;
}

static void apply_motor(bts760_motor_t command)
{
    uint32_t pwm_abs = command.pwm_percent < 0 ? -command.pwm_percent : command.pwm_percent;
    bool run = command.enabled && pwm_abs != 0;
    uint32_t duty = run ? (pwm_abs * MOTOR_PWM_MAX) / 100U : 0;
    uint32_t rpwm_duty = command.pwm_percent > 0 ? duty : 0;
    uint32_t lpwm_duty = command.pwm_percent < 0 ? duty : 0;

    ESP_ERROR_CHECK(gpio_set_level(MOTOR_REN_GPIO, run));
    ESP_ERROR_CHECK(gpio_set_level(MOTOR_LEN_GPIO, run));
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, MOTOR_RPWM_CHANNEL, rpwm_duty));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, MOTOR_RPWM_CHANNEL));
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, MOTOR_LPWM_CHANNEL, lpwm_duty));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, MOTOR_LPWM_CHANNEL));

    ESP_LOGI(TAG, "apply pwm=%d duty=%" PRIu32, command.pwm_percent, duty);
}

static void motor_task(void *arg)
{
    (void)arg;

    uint32_t last_revision = UINT32_MAX;

    while (true) {
        bts760_motor_t command = motor_copy();

        if (command.revision != last_revision) {
            apply_motor(command);
            last_revision = command.revision;
        }

        vTaskDelay(pdMS_TO_TICKS(MOTOR_TASK_DELAY_MS));
    }
}

void bts760_motor_init(void)
{
    motor_lock = xSemaphoreCreateMutex();

    gpio_config_t enable_pins = {
        .pin_bit_mask = (1ULL << MOTOR_REN_GPIO) | (1ULL << MOTOR_LEN_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&enable_pins));
    ESP_ERROR_CHECK(gpio_set_level(MOTOR_REN_GPIO, 0));
    ESP_ERROR_CHECK(gpio_set_level(MOTOR_LEN_GPIO, 0));

    ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .timer_num = LEDC_TIMER_0,
        .duty_resolution = MOTOR_PWM_RES,
        .freq_hz = MOTOR_PWM_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t rpwm = {
        .gpio_num = MOTOR_RPWM_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = MOTOR_RPWM_CHANNEL,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&rpwm));

    ledc_channel_config_t lpwm = {
        .gpio_num = MOTOR_LPWM_GPIO,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = MOTOR_LPWM_CHANNEL,
        .timer_sel = LEDC_TIMER_0,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&lpwm));

    ESP_LOGI(TAG, "pins: RPWM=%d LPWM=%d R_EN=%d L_EN=%d",
             MOTOR_RPWM_GPIO,
             MOTOR_LPWM_GPIO,
             MOTOR_REN_GPIO,
             MOTOR_LEN_GPIO);

    bts760_motor_stop();
}

void bts760_motor_start_task(void)
{
    xTaskCreate(motor_task, "motor_task", 3072, NULL, 8, NULL);
}

void bts760_motor_set_pwm(int pwm_percent)
{
    xSemaphoreTake(motor_lock, portMAX_DELAY);

    motor.pwm_percent = clamp_pwm(pwm_percent);
    motor.enabled = motor.pwm_percent != 0;
    motor.revision++;

    xSemaphoreGive(motor_lock);
}

void bts760_motor_stop(void)
{
    bts760_motor_set_pwm(0);
}

bts760_motor_t bts760_motor_get(void)
{
    return motor_copy();
}
