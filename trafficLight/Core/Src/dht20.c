#include "main.h"
#include "dht20.h"
#include "scheduler.h"                  // SCH_Add_Task, TICK_MS





extern I2C_HandleTypeDef hi2c1;         // created by CubeMX in main.c

#define DHT20_CONVERT_MS    100         // datasheet: wait >= 80 ms after the trigger
#define DHT20_I2C_TIMEOUT   20          // ms

static int16_t  temperature_x10 = 0;    // tenths of a degree C
static uint16_t humidity_x10    = 0;    // tenths of a percent
static uint8_t  valid           = 0;





/* CRC-8, polynomial 0x31, start value 0xFF (as in the datasheet) */
static uint8_t crc8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8; b++)
            crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
    }
    return crc;
}


/* One-shot task, runs DHT20_CONVERT_MS after the trigger */
static void dht20_read(void)
{
    uint8_t d[7];
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, d, 7, DHT20_I2C_TIMEOUT) != HAL_OK)
    {
        valid = 0;
        return;
    }
    // d[0] = status: bit 7 = busy, bit 3 = calibrated. d[6] = CRC of d[0..5].
    if ((d[0] & 0x80) || !(d[0] & 0x08) || crc8(d, 6) != d[6])
    {
        valid = 0;
        return;
    }
    // 20-bit raw values: humidity = d[1] d[2] d[3](high nibble), temperature = d[3](low nibble) d[4] d[5]
    uint32_t raw_h = ((uint32_t)d[1] << 12) | ((uint32_t)d[2] << 4) | (d[3] >> 4);
    uint32_t raw_t = ((uint32_t)(d[3] & 0x0F) << 16) | ((uint32_t)d[4] << 8) | d[5];

    // humidity % = raw / 2^20 * 100      temperature C = raw / 2^20 * 200 - 50   (both in tenths)
    humidity_x10    = (uint16_t)((raw_h * 1000UL) >> 20);
    temperature_x10 = (int16_t)((int32_t)((raw_t * 2000UL) >> 20) - 500);
    valid = 1;
}


/* Scheduler task, period ~2 s: start a measurement, then schedule the read */
void dht20_trigger(void)
{
    uint8_t cmd[3] = { 0xAC, 0x33, 0x00 };
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, cmd, 3, DHT20_I2C_TIMEOUT) != HAL_OK)
    {
        valid = 0;                      // sensor did not answer: nothing to read
        return;
    }
    SCH_Add_Task(dht20_read, DHT20_CONVERT_MS / TICK_MS, 0);    // one-shot task
}


uint8_t dht20_is_valid(void)
{
    return valid;
}


int16_t dht20_get_temperature(void)
{
    return temperature_x10;
}


uint16_t dht20_get_humidity(void)
{
    return humidity_x10;
}
