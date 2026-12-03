#include "main.h"
#include "traffic_light.h"

#define NO_OF_ROADS     2

typedef struct
{
    GPIO_TypeDef *portA;
    uint16_t      pinA;
    GPIO_TypeDef *portB;
    uint16_t      pinB;
} sLight;

// Index 0 = road 1 (D3, D4), index 1 = road 2 (D5, D6).
// The names are the User Labels set in the .ioc file.
static const sLight lights[NO_OF_ROADS] =
{
    { TL1_A_GPIO_Port, TL1_A_Pin, TL1_B_GPIO_Port, TL1_B_Pin },
    { TL2_A_GPIO_Port, TL2_A_Pin, TL2_B_GPIO_Port, TL2_B_Pin },
};

// Matches the default output level (low) set in the .ioc: both modules start OFF
static TrafficColor current[NO_OF_ROADS] = { OFF, OFF };


uint8_t traffic_set(uint8_t road, TrafficColor color)
{
    if (road < 1 || road > NO_OF_ROADS) return 0;
    uint8_t me    = road - 1;
    uint8_t other = 1 - me;
    uint8_t ok    = 1;

    // never allow both roads to be green at the same time
    if (color == GREEN && current[other] == GREEN)
    {
        color = RED;
        ok = 0;
    }

    current[me] = color;
    HAL_GPIO_WritePin(lights[me].portA, lights[me].pinA, (color >> 1) & 1);
    HAL_GPIO_WritePin(lights[me].portB, lights[me].pinB,  color       & 1);
    return ok;
}


TrafficColor traffic_get(uint8_t road)
{
    if (road < 1 || road > NO_OF_ROADS) return OFF;
    return current[road - 1];
}
