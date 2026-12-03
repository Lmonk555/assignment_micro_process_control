#include <string.h>
#include "main.h"
#include "lcd.h"

extern I2C_HandleTypeDef hi2c1;         // created by CubeMX in main.c

// PCF8574 backpack wiring (the most common one): P0=RS P1=RW P2=EN P3=backlight P4..P7=D4..D7
// If the LCD shows garbage or nothing, check these four bits against your backpack.
#define LCD_RS          0x01
#define LCD_EN          0x04
#define LCD_BL          0x08            // backlight on

#define LCD_I2C_TIMEOUT 50              // ms, only reached if the bus is stuck
#define LCD_START_WAIT  5               // ticks (50 ms) of power-up wait before the first step
#define LCD_INIT_STEPS  9

static const uint8_t row_addr[4] = { 0x00, 0x40, 0x14, 0x54 };   // DDRAM start of each row

static uint8_t frame[LCD_ROWS][LCD_COLS];   // what we want on the screen
static uint8_t shown[LCD_ROWS][LCD_COLS];   // what the screen shows now
static uint8_t init_step = 0;
static uint8_t start_wait = LCD_START_WAIT;


/* A byte becomes 4 I2C bytes: high nibble then low nibble, each with an EN pulse.
 * One I2C byte takes ~90 us, far more than the 37 us the LCD needs per write. */
static uint8_t *put_byte(uint8_t *p, uint8_t value, uint8_t rs)
{
    uint8_t hi = (value & 0xF0)        | LCD_BL | rs;
    uint8_t lo = ((value << 4) & 0xF0) | LCD_BL | rs;
    *p++ = hi | LCD_EN;
    *p++ = hi;
    *p++ = lo | LCD_EN;
    *p++ = lo;
    return p;
}


static uint8_t *put_nibble(uint8_t *p, uint8_t nibble)      // only used before 4-bit mode
{
    uint8_t v = (nibble << 4) | LCD_BL;
    *p++ = v | LCD_EN;
    *p++ = v;
    return p;
}


/* One start-up step per call. Returns 1 on success; on an I2C error the same
 * step is simply repeated on the next tick. */
static uint8_t init_run_step(uint8_t step)
{
    uint8_t buf[4];
    uint8_t *end;
    switch (step)
    {
        case 0: case 1: case 2: end = put_nibble(buf, 0x3);          break;  // 8-bit mode, 3 times
        case 3:                 end = put_nibble(buf, 0x2);          break;  // switch to 4-bit mode
        case 4:                 end = put_byte(buf, 0x28, 0);        break;  // 4-bit, 2 lines, 5x8 font
        case 5:                 end = put_byte(buf, 0x08, 0);        break;  // display off
        case 6:                 end = put_byte(buf, 0x01, 0);        break;  // clear (needs 1.5 ms, next tick is 10 ms away)
        case 7:                 end = put_byte(buf, 0x06, 0);        break;  // entry mode: move right
        default:                end = put_byte(buf, 0x0C, 0);        break;  // display on, no cursor
    }
    return HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR, buf, (uint16_t)(end - buf), LCD_I2C_TIMEOUT) == HAL_OK;
}


static void send_row(uint8_t row)
{
    uint8_t buf[4 + 4 * LCD_COLS];
    uint8_t *p = put_byte(buf, (uint8_t)(0x80 | row_addr[row]), 0);     // set the cursor to the row start
    for (uint8_t c = 0; c < LCD_COLS; c++)
        p = put_byte(p, frame[row][c], LCD_RS);
    if (HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR, buf, (uint16_t)(p - buf), LCD_I2C_TIMEOUT) == HAL_OK)
        memcpy(shown[row], frame[row], LCD_COLS);                       // else: retried next tick
}


void lcd_init(void)
{
    memset(frame, ' ', sizeof(frame));
    memset(shown, 0, sizeof(shown));        // differs from the spaces: every row is sent once
    init_step  = 0;
    start_wait = LCD_START_WAIT;
}


/* Scheduler task, period = 1 tick (10 ms) */
void lcd_task(void)
{
    if (init_step < LCD_INIT_STEPS)
    {
        if (start_wait > 0) { start_wait--; return; }
        if (init_run_step(init_step)) init_step++;
        return;
    }
    for (uint8_t r = 0; r < LCD_ROWS; r++)
    {
        if (memcmp(frame[r], shown[r], LCD_COLS) != 0)
        {
            send_row(r);                    // one row per call keeps every task short
            return;
        }
    }
}


void lcd_clear(void)
{
    memset(frame, ' ', sizeof(frame));
}


void lcd_print(uint8_t row, uint8_t col, const char *str)
{
    if (row >= LCD_ROWS) return;
    while (*str != '\0' && col < LCD_COLS)
        frame[row][col++] = (uint8_t)*str++;
}


uint8_t lcd_is_ready(void)
{
    return init_step >= LCD_INIT_STEPS;
}
