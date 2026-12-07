#include "servo.h"
#include <zephyr/sys/printk.h>

int servo_init(const struct device *pwm)
{
    if (!device_is_ready(pwm)) {
        printk("[ERROR] Servo PWM not ready\n");
        return -1;
    }

    /* Always start in armed position */
    servo_arm(pwm);
    printk("[OK] Servo initialized — ARMED\n");
    return 0;
}

void servo_arm(const struct device *pwm)
{
    pwm_set(pwm, SERVO_CHANNEL,
            PWM_USEC(PWM_PERIOD_US),
            PWM_USEC(SERVO_ARMED_US),
            0);
    printk("[SERVO] Position: ARMED\n");
}

void servo_release(const struct device *pwm)
{
    pwm_set(pwm, SERVO_CHANNEL,
            PWM_USEC(PWM_PERIOD_US),
            PWM_USEC(SERVO_RELEASED_US),
            0);
    printk("[SERVO] Position: RELEASED — canister fired!\n");
}