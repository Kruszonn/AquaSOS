#ifndef SERVO_H
#define SERVO_H

#include <zephyr/drivers/pwm.h>

/* DS3225 — 90° digital servo */
#define SERVO_CHANNEL       0
#define PWM_PERIOD_US       20000U  /* 50Hz */
#define SERVO_ARMED_US      500U    /* 0°  — armed   */
#define SERVO_RELEASED_US   2500U   /* 90° — released */

int  servo_init(const struct device *pwm);
void servo_arm(const struct device *pwm);
void servo_release(const struct device *pwm);

#endif