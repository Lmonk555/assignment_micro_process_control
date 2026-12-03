/* traffic_light.h - drives the two light modules (one per road)
 *
 * Each module has 2 signal pins (A, B). Measured in Step 3.2:
 *      A B   light
 *      0 0   off
 *      0 1   amber (yellow)
 *      1 0   green
 *      1 1   red
 * The enum values below ARE those two bits (A = bit 1, B = bit 0).
 */
#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include <stdint.h>

typedef enum
{
    OFF   = 0,      // A=0 B=0
    AMBER = 1,      // A=0 B=1
    GREEN = 2,      // A=1 B=0
    RED   = 3       // A=1 B=1
} TrafficColor;

/* Set the light of road 1 or road 2.
 * Safety interlock: if the other road is GREEN, a request for GREEN is refused,
 * this road is shown RED instead and 0 is returned. Returns 1 when applied.
 * To go from "road 1 green" to "road 2 green", turn road 1 to AMBER/RED first. */
uint8_t      traffic_set(uint8_t road, TrafficColor color);

/* Colour currently shown on road 1 or 2 (OFF for an invalid road). */
TrafficColor traffic_get(uint8_t road);

#endif /* INC_TRAFFIC_LIGHT_H_ */
