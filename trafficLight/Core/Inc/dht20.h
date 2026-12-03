/* dht20.h - DHT20 temperature and humidity sensor (I2C), no HAL_Delay
 *
 * A reading takes two steps because the sensor needs >= 80 ms to measure:
 * dht20_trigger() starts the measurement and schedules a ONE-SHOT task that
 * reads the result 100 ms later. Add only the trigger to the scheduler:
 *
 *     SCH_Add_Task(dht20_trigger, 20, 200);    // first reading after 200 ms, then every 2 s
 *
 * Values are integers in tenths, so no float printing is needed:
 *     dht20_get_temperature() == 253  ->  25.3 C
 *     dht20_get_humidity()    == 601  ->  60.1 %RH
 */
#ifndef INC_DHT20_H_
#define INC_DHT20_H_





#include <stdint.h>

#define DHT20_ADDR  (0x38 << 1)     // 7-bit address 0x38 (fixed), shifted for HAL





void     dht20_trigger(void);               // scheduler task, period ~2 s
uint8_t  dht20_is_valid(void);              // 1 = the last reading was complete and passed its CRC
int16_t  dht20_get_temperature(void);       // tenths of a degree Celsius
uint16_t dht20_get_humidity(void);          // tenths of a percent relative humidity





#endif /* INC_DHT20_H_ */
