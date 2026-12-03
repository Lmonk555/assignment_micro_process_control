#include <stdio.h>
#include "global.h"
#include "lcd.h"
#include "dht20.h"

SystemState status = AUTO_INIT;         // power-on state: automatic mode

// default durations in seconds, always red = green + amber
uint8_t time_red   = 5;
uint8_t time_green = 3;
uint8_t time_amber = 2;


void global_show_env(const char *label)
{
    char line[LCD_COLS + 1];
    if (dht20_is_valid())
    {
        int t = dht20_get_temperature();            // tenths of a degree
        int a = (t < 0) ? -t : t;
        snprintf(line, sizeof(line), "%-4s T%s%d.%dC H%d%%", label,
                 (t < 0) ? "-" : "", a / 10, a % 10, dht20_get_humidity() / 10);
    }
    else
    {
        snprintf(line, sizeof(line), "%-4s no sensor", label);
    }
    lcd_print(1, 0, line);
}
