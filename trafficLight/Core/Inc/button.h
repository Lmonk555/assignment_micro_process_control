#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_





#include <stdint.h>

#define NO_OF_BUTTONS   4
#define LONG_PRESS_MS   1000    // hold time that counts as a long press



void    button_init(void);                      // call once, before the scheduler runs
void    button_read(void);                      // scheduler task, once per tick (10 ms)

uint8_t isButtonPressed(uint8_t index);         // 1 ONCE per press (on the debounced press), then cleared
uint8_t isButtonLongPressed(uint8_t index);     // 1 ONCE when held for LONG_PRESS_MS, then cleared
uint8_t isButtonHeld(uint8_t index);            // 1 while the button is held down (not cleared)
void    button_clear_events(void);              // drop unread events, call when switching modes





#endif /* INC_BUTTON_H_ */
