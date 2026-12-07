#ifndef BUZZER_H
#define BUZZER_H

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#define BUZZER_PIN 12  /* P0.12 */

int  buzzer_init(const struct device *gpio);
void buzzer_beep(const struct device *gpio, int times, int duration_ms);
void buzzer_alarm(const struct device *gpio);  /* continuous alarm */
void buzzer_stop(const struct device *gpio);

#endif