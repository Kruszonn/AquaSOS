#include "sensors.h"
#include <zephyr/sys/printk.h>
#include <stdlib.h>

static const struct device *_i2c;

int sensors_init(const struct device *gpio, const struct device *i2c)
{
    _i2c = i2c;

    gpio_pin_configure(gpio, BUTTON_PIN,    GPIO_INPUT | GPIO_PULL_UP);
    gpio_pin_configure(gpio, HALL_PIN,      GPIO_INPUT | GPIO_PULL_UP);
    gpio_pin_configure(gpio, ACCEL_INT_PIN, GPIO_INPUT);
    printk("[OK] GPIO sensory zainicjalizowane\n");

    /* Weryfikacja LIS3DHTR */
    uint8_t whoami = 0;
    int ret = i2c_reg_read_byte(i2c, LIS3DHTR_ADDR,
                                LIS3DHTR_REG_WHOAMI, &whoami);
    if (ret != 0) {
        printk("[WARN] LIS3DHTR nie odpowiada (ret=%d)\n", ret);
        return -1;
    }
    if (whoami != LIS3DHTR_WHOAMI_VAL) {
        printk("[WARN] LIS3DHTR nieoczekiwane ID: 0x%02X\n", whoami);
        return -1;
    }
    printk("[OK] LIS3DHTR — ID: 0x%02X\n", whoami);

    /* Włącz akcelerometr: 100Hz, wszystkie osie */
    ret = i2c_reg_write_byte(i2c, LIS3DHTR_ADDR,
                             LIS3DHTR_REG_CTRL1, 0x57);
    if (ret != 0) {
        printk("[WARN] LIS3DHTR konfiguracja nieudana\n");
        return -1;
    }
    printk("[OK] LIS3DHTR — 100Hz, ±2g\n");
    return 0;
}

/* ── Czujnik Halla — tryb DRONE ───────────────────────── */
bool hall_confirmed_drop(const struct device *gpio)
{
    /*
     * README: "gdy boja siedzi w zasobniku — Hall wykrywa magnes"
     * Magnes obecny → pin LOW (pull-up + magnes zwiera)
     * Magnes nieobecny → pin HIGH
     *
     * Zrzut potwierdzony gdy pin jest HIGH przez
     * HALL_DROP_CONFIRM_MS ms bez przerwy
     * → eliminuje fałszywe triggery podczas lotu
     */
    if (gpio_pin_get(gpio, HALL_PIN) == 0) {
        /* Magnes nadal wykryty — nie zrzucono */
        return false;
    }

    /* Brak magnesu — liczymy czas */
    int elapsed = 0;
    while (gpio_pin_get(gpio, HALL_PIN) == 1) {
        k_sleep(K_MSEC(100));
        elapsed += 100;

        if (elapsed >= HALL_DROP_CONFIRM_MS) {
            printk("[HALL] Zrzut potwierdzony (%d ms bez magnesu)\n",
                   elapsed);
            return true;
        }
    }

    /* Magnes wrócił — fałszywy alarm */
    printk("[HALL] Fałszywy alarm — magnes wrócił\n");
    return false;
}

/* ── Przycisk — tryb RĘCZNY ───────────────────────────── */
bool button_arm_requested(const struct device *gpio)
{
    /*
     * README: "użytkownik trzyma przycisk 3 sekundy
     * → sygnał dźwiękowy = system uzbrojony"
     *
     * To jest PRODUKCYJNA funkcja trybu ręcznego
     * nie tryb testowy
     */
    if (gpio_pin_get(gpio, BUTTON_PIN) != 0) {
        return false;  /* nie wciśnięty */
    }

    int elapsed = 0;
    while (gpio_pin_get(gpio, BUTTON_PIN) == 0) {
        k_sleep(K_MSEC(100));
        elapsed += 100;
        if (elapsed >= BUTTON_HOLD_MS) {
            printk("[BUTTON] Uzbrojenie potwierdzone (%d ms)\n",
                   elapsed);
            return true;
        }
    }

    printk("[BUTTON] Zwolniony za wcześnie (%d ms)\n", elapsed);
    return false;
}

/* ── Akcelerometr — uderzenie o wodę ──────────────────── */
bool accel_detected_impact(const struct device *i2c)
{
    uint8_t buf[6];
    int ret = i2c_burst_read(i2c, LIS3DHTR_ADDR,
                             LIS3DHTR_REG_OUT_X_L | 0x80,
                             buf, 6);
    if (ret != 0) {
        printk("[WARN] Błąd odczytu akcelerometru\n");
        return false;
    }

    int16_t x = (int16_t)((buf[1] << 8) | buf[0]);
    int16_t y = (int16_t)((buf[3] << 8) | buf[2]);
    int16_t z = (int16_t)((buf[5] << 8) | buf[4]);

    if (abs(x) > IMPACT_THRESHOLD ||
        abs(y) > IMPACT_THRESHOLD ||
        abs(z) > IMPACT_THRESHOLD) {
        printk("[ACCEL] Uderzenie! x=%d y=%d z=%d\n", x, y, z);
        return true;
    }
    return false;
}