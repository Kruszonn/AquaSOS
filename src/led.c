#include "led.h"
#include <zephyr/sys/printk.h>

static bool _blink_active = false;

int led_init(const struct device *gpio)
{
    int ret = gpio_pin_configure(gpio, LED_PIN, GPIO_OUTPUT_INACTIVE);
    if (ret != 0) {
        printk("[ERROR] LED init failed\n");
        return ret;
    }
    printk("[OK] LED initialized\n");
    return 0;
}

void led_on(const struct device *gpio)
{
    _blink_active = false;
    gpio_pin_set(gpio, LED_PIN, 1);
}

void led_off(const struct device *gpio)
{
    _blink_active = false;
    gpio_pin_set(gpio, LED_PIN, 0);
}

void led_blink(const struct device *gpio)
{
    /*
     * Miga rytmicznie co sekundę
     * 100ms ON, 900ms OFF — typowy sygnał ratunkowy
     * Wywołuj w pętli głównej w STATE_DEPLOYED
     */
    gpio_pin_set(gpio, LED_PIN, 1);
    k_sleep(K_MSEC(100));
    gpio_pin_set(gpio, LED_PIN, 0);
    k_sleep(K_MSEC(900));
}

void led_stop(const struct device *gpio)
{
    _blink_active = false;
    gpio_pin_set(gpio, LED_PIN, 0);
}