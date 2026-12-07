#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/i2c.h>
#include <hal/nrf_power.h>

#include "buzzer.h"
#include "servo.h"
#include "sensors.h"
#include "led.h"
#include "comms.h"

/* ── Power pins ───────────────────────────────────────── */
#define POWER_ENABLE_PIN    6   /* P0.06 */
#define POWER_CT_PIN        4   /* P0.04 */

/* ── GPS interwał ─────────────────────────────────────── */
#define GPS_TX_INTERVAL_MS  2000

/*
 * ══════════════════════════════════════════════════════
 *  STANY SYSTEMU
 *
 *  STATE_STANDBY   → boja w zasobniku / przed aktywacją
 *                    deep sleep aktywny (~7.6µA)
 *
 *  STATE_ARMED     → system uzbrojony, czeka na wodę
 *                    akcelerometr polling co 50ms
 *
 *  STATE_INFLATING → odpala CO2, stan przejściowy
 *
 *  STATE_DEPLOYED  → boja w wodzie
 *                    GPS + LoRa + LED aktywne
 * ══════════════════════════════════════════════════════
 */
typedef enum {
    STATE_STANDBY,
    STATE_ARMED,
    STATE_INFLATING,
    STATE_DEPLOYED
} aquasos_state_t;

static aquasos_state_t state = STATE_STANDBY;

/* ── Uchwyty ──────────────────────────────────────────── */
static const struct device *gpio0;
static const struct device *pwm0;
static const struct device *i2c0;

/* ── Callbacki przerwań GPIO ──────────────────────────── */
static struct gpio_callback hall_cb_data;
static struct gpio_callback button_cb_data;

static void hall_wakeup_handler(const struct device *dev,
                                struct gpio_callback *cb,
                                uint32_t pins)
{
    /* Samo przerwanie budzi CPU — logika w main() */
    ARG_UNUSED(dev);
    ARG_UNUSED(cb);
    ARG_UNUSED(pins);
}

static void button_wakeup_handler(const struct device *dev,
                                  struct gpio_callback *cb,
                                  uint32_t pins)
{
    ARG_UNUSED(dev);
    ARG_UNUSED(cb);
    ARG_UNUSED(pins);
}

static void setup_wakeup_interrupts(void)
{
    /* Hall — przerwanie na zmianę stanu (magnes pojawia się/znika) */
    gpio_pin_interrupt_configure(gpio0, HALL_PIN,
                                 GPIO_INT_EDGE_BOTH);
    gpio_init_callback(&hall_cb_data,
                       hall_wakeup_handler,
                       BIT(HALL_PIN));
    gpio_add_callback(gpio0, &hall_cb_data);

    /* Przycisk — przerwanie na wciśnięcie */
    gpio_pin_interrupt_configure(gpio0, BUTTON_PIN,
                                 GPIO_INT_EDGE_FALLING);
    gpio_init_callback(&button_cb_data,
                       button_wakeup_handler,
                       BIT(BUTTON_PIN));
    gpio_add_callback(gpio0, &button_cb_data);

    printk("[OK] Przerwania wybudzenia skonfigurowane\n");
}

/* ── GPS transmisja ───────────────────────────────────── */
static void transmit_gps(void)
{
    gps_position_t pos;
    comms_get_gps(&pos);
    comms_send_position(&pos);
}

/* ── Sekwencja inflacji ───────────────────────────────── */
static void trigger_inflation(void)
{
    printk("\n[AQUASOS] !! UDERZENIE O WODĘ !!\n");
    printk("[AQUASOS] Odpalam CO2...\n");
    state = STATE_INFLATING;

    servo_release(pwm0);
    k_sleep(K_MSEC(500));
    buzzer_beep(gpio0, 3, 500);

    state = STATE_DEPLOYED;
    printk("[AQUASOS] Boja nadmuchana!\n");
    printk("[AQUASOS] GPS + LoRa + LED aktywne\n\n");
}

/* ── Main ─────────────────────────────────────────────── */
int main(void)
{
    printk("\n==========================================\n");
    printk("  AquaSOS — Intelligent Rescue Buoy\n");
    printk("  FW v0.3 | nRF52840 + Wio-WM1110\n");
    printk("  ETI Gdańsk + AREX Gdynia\n");
    printk("==========================================\n\n");

    /* ── Sprawdź przyczynę restartu ───────────────────── */
    uint32_t reset_reason = nrf_power_resetreas_get(NRF_POWER);
    nrf_power_resetreas_clear(NRF_POWER, reset_reason);

    if (reset_reason & NRF_POWER_RESETREAS_OFF_MASK) {
        /*
         * Restart po wybudzeniu z System OFF
         * Sprawdzamy co wywołało wybudzenie
         * Potrzebujemy tylko GPIO do sprawdzenia
         */
        printk("[AQUASOS] Wybudzenie z deep sleep\n");

        gpio0 = DEVICE_DT_GET(DT_NODELABEL(gpio0));
        if (!device_is_ready(gpio0)) {
            printk("[ERROR] GPIO po wybudzeniu\n");
            goto full_init;
        }

        gpio_pin_configure(gpio0, HALL_PIN,
                           GPIO_INPUT | GPIO_PULL_UP);
        gpio_pin_configure(gpio0, BUTTON_PIN,
                           GPIO_INPUT | GPIO_PULL_UP);

        /* Daj czas na stabilizację pinów */
        k_sleep(K_MSEC(50));

        if (hall_confirmed_drop(gpio0)) {
            printk("[AQUASOS] Wybudzenie przez Hall → ARMED\n");
            state = STATE_ARMED;
            goto full_init;
        }

        if (button_arm_requested(gpio0)) {
            printk("[AQUASOS] Wybudzenie przez przycisk → ARMED\n");
            state = STATE_ARMED;
            goto full_init;
        }

        /* Fałszywy alarm — wróć do deep sleep */
        printk("[AQUASOS] Fałszywy alarm → wracam do sleep\n");
        k_sleep(K_MSEC(10));
        nrf_power_system_off(NRF_POWER);
    }

full_init:
    /* ── Pełna inicjalizacja ──────────────────────────── */
    gpio0 = DEVICE_DT_GET(DT_NODELABEL(gpio0));
    pwm0  = DEVICE_DT_GET(DT_NODELABEL(pwm0));
    i2c0  = DEVICE_DT_GET(DT_NODELABEL(i2c0));

    if (!device_is_ready(gpio0)) { printk("[ERROR] GPIO\n");  return -1; }
    if (!device_is_ready(i2c0))  { printk("[ERROR] I2C\n");   return -1; }

    /* Zasilanie */
    gpio_pin_configure(gpio0, POWER_ENABLE_PIN, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure(gpio0, POWER_CT_PIN,     GPIO_INPUT);

    /* Inicjalizacja podsystemów */
    buzzer_init(gpio0);
    led_init(gpio0);
    servo_init(pwm0);
    sensors_init(gpio0, i2c0);
    setup_wakeup_interrupts();
    comms_init();

    /* Boot OK */
    if (state == STATE_STANDBY) {
        printk("[AQUASOS] Stan → STANDBY\n\n");
        buzzer_beep(gpio0, 1, 100);
    } else if (state == STATE_ARMED) {
        printk("[AQUASOS] Stan → ARMED\n\n");
        buzzer_beep(gpio0, 2, 200);
    }

    /* ── Główna pętla ─────────────────────────────────── */
    while (1) {
        switch (state) {

        case STATE_STANDBY:
            /*
             * Wchodzi tu tylko przy świeżym starcie
             * (nie po wybudzeniu — to obsługuje blok powyżej)
             *
             * Konfigurujemy przerwania i idziemy w System OFF
             * CPU restartuje się po wybudzeniu przez Hall/przycisk
             */
            printk("[AQUASOS] Wchodzę w deep sleep...\n");
            k_sleep(K_MSEC(10));
            nrf_power_system_off(NRF_POWER);
            break; /* nigdy nie dojdzie tutaj */

        case STATE_ARMED:
            /*
             * System uzbrojony — czeka na uderzenie o wodę
             * GPS nadaje żeby pilot widział pozycję
             * Akcelerometr sprawdzany co 50ms
             */
            transmit_gps();

            if (accel_detected_impact(i2c0)) {
                trigger_inflation();
            }

            k_sleep(K_MSEC(50));
            break;

        case STATE_DEPLOYED:
            /*
             * Boja w wodzie, nadmuchana
             * GPS + LoRa co 2 sekundy
             * LED miga co sekundę
             */
            transmit_gps();
            led_blink(gpio0);
            break;

        case STATE_INFLATING:
            /* Stan przejściowy */
            k_sleep(K_MSEC(100));
            break;

        default:
            break;
        }
    }

    return 0;
}

