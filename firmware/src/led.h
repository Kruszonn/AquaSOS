#ifndef LED_H
#define LED_H

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#define LED_PIN 19  //P0.19 pin 61 D3 APT1608SGC

int  led_init(const struct device *gpio);
void led_on(const struct device *gpio);
void led_off(const struct device *gpio);
void led_blink(const struct device *gpio);  /* 1 mignięcie co sekundę */
void led_stop(const struct device *gpio);

#endif
