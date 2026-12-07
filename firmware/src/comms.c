#include "comms.h"
#include <zephyr/sys/printk.h>

/* 
 * TODO: implement Wio-WM1110 GNSS and LoRa drivers
 * Skeleton only — returns dummy data for now
 */

int comms_init(void)
{
    /* TESTOWE: nie mamy jeszcze GPS ani LoRa, więc tylko logujemy */
    printk("[OK] Comms initialized (stub)\n");
    return 0;
}

bool comms_get_gps(gps_position_t *pos)
{
    /* TESTOWE: zwracamy stałą pozycję Gdańska, bo nie mamy jeszcze GPS */
    pos->latitude  = 54.3520;  /* Gdańsk placeholder */
    pos->longitude = 18.6466;
    pos->altitude  = 0.0f;
    pos->valid     = false;    /* false until real GPS implemented */
    return pos->valid;
}

int comms_send_position(const gps_position_t *pos)
{
    /* Testowe  */
    printk("[LORA] TX → lat: %lld lon: %lld (stub)\n",
           (long long)(pos->latitude  * 1e6),
           (long long)(pos->longitude * 1e6));
    return 0;
}