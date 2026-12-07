#ifndef COMMS_H
#define COMMS_H

#include <stdbool.h>

/* GPS position structure */
typedef struct {
    double latitude;
    double longitude;
    float  altitude;
    bool   valid;
} gps_position_t;

int  comms_init(void);
bool comms_get_gps(gps_position_t *pos);
int  comms_send_position(const gps_position_t *pos);

#endif