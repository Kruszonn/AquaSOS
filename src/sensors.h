#ifndef SENSORS_H
#define SENSORS_H

#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/i2c.h>
#include <stdbool.h>

/* ── Piny ─────────────────────────────────────────────── */
#define BUTTON_PIN      18  /* P0.18 — przycisk, active LOW, pull-up */
#define HALL_PIN         8  /* P0.08 — czujnik Halla, active LOW     */
#define ACCEL_INT_PIN   29  /* P0.29 — przerwanie LIS3DHTR           */

/* ── LIS3DHTR ─────────────────────────────────────────── */
#define LIS3DHTR_ADDR           0x19
#define LIS3DHTR_REG_WHOAMI     0x0F
#define LIS3DHTR_WHOAMI_VAL     0x33
#define LIS3DHTR_REG_CTRL1      0x20
#define LIS3DHTR_REG_OUT_X_L    0x28

/*
 * Próg uderzenia o wodę — ~2g
 * Dostosuj po testach fizycznych
 */
#define IMPACT_THRESHOLD    32768

/*
 * Czas bez magnesu zanim uznamy zrzut za pewny
 * Zabezpieczenie przed fałszywym triggerem
 */
#define HALL_DROP_CONFIRM_MS    2000   /* 2 sekundy bez magnesu */

/* Czas przytrzymania przycisku — tryb ręczny */
#define BUTTON_HOLD_MS          3000   /* 3 sekundy */

/* ── Funkcje ──────────────────────────────────────────── */
int  sensors_init(const struct device *gpio, const struct device *i2c);

/*
 * Tryb DRONE: magnes NIE wykryty przez HALL_DROP_CONFIRM_MS
 * → boja została zrzucona
 */
bool hall_confirmed_drop(const struct device *gpio);

/*
 * Tryb RĘCZNY: przycisk przytrzymany przez BUTTON_HOLD_MS
 * → użytkownik świadomie aktywuje system
 */
bool button_arm_requested(const struct device *gpio);

/* Akcelerometr: uderzenie o wodę */
bool accel_detected_impact(const struct device *i2c);

#endif