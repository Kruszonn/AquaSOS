#include "buzzer.h"
#include <zephyr/sys/printk.h>

static bool alarm_active = false;

int buzzer_init(const struct device *gpio)
{
    int ret = gpio_pin_configure(gpio, BUZZER_PIN, GPIO_OUTPUT_INACTIVE);
    if (ret != 0) {
        printk("[ERROR] Buzzer init failed\n");
        return ret;
    }
    printk("[OK] Buzzer initialized\n");
    return 0;
}

void buzzer_beep(const struct device *gpio, int times, int duration_ms)
{
    for (int i = 0; i < times; i++) {
        gpio_pin_set(gpio, BUZZER_PIN, 1);
        k_sleep(K_MSEC(duration_ms));
        gpio_pin_set(gpio, BUZZER_PIN, 0);
        k_sleep(K_MSEC(duration_ms));
    }
}

void buzzer_alarm(const struct device *gpio)
{
    alarm_active = true;
    while (alarm_active) {
        gpio_pin_set(gpio, BUZZER_PIN, 1);
        k_sleep(K_MSEC(100));
        gpio_pin_set(gpio, BUZZER_PIN, 0);
        k_sleep(K_MSEC(100));
    }
}

void buzzer_stop(const struct device *gpio)
{
    alarm_active = false;
    gpio_pin_set(gpio, BUZZER_PIN, 0);
}