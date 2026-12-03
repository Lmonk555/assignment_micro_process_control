#ifndef INC_LCD_H_
#define INC_LCD_H_





#include <stdint.h>

#define LCD_ADDR    (0x21 << 1)     // 7-bit address from the I2C scan (Step 3.4), shifted for HAL
#define LCD_COLS    16
#define LCD_ROWS    2               // 2 for a 16x2 LCD; 4 for a 20x4 (and set LCD_COLS to 20)





void    lcd_init(void);             // call once, before the scheduler runs
void    lcd_task(void);             // scheduler task, period = 1 tick
void    lcd_clear(void);            // blank the buffer (nothing is sent until the text differs)
void    lcd_print(uint8_t row, uint8_t col, const char *str);   // write text, clipped at the line end
uint8_t lcd_is_ready(void);         // 1 once the start-up sequence has finished





#endif /* INC_LCD_H_ */
