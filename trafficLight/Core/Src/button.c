#include "main.h"
#include "button.h"
#include "scheduler.h"





// Buttons with a pull-up read 0 when pressed (active-low), as in Lab 3.
#define BUTTON_IS_PRESSED   GPIO_PIN_RESET
#define BUTTON_IS_RELEASED  GPIO_PIN_SET

#define LONG_PRESS_TICKS    (LONG_PRESS_MS / TICK_MS)

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t      pin;
} sButton;

// Index i of every array below belongs to buttons[i]. The names are the
// User Labels set in the .ioc file.
static const sButton buttons[NO_OF_BUTTONS] =
{
    { BTN_1_GPIO_Port, BTN_1_Pin },
    { BTN_2_GPIO_Port, BTN_2_Pin },
    { BTN_3_GPIO_Port, BTN_3_Pin },
    { BTN_4_GPIO_Port, BTN_4_Pin },
};

static GPIO_PinState debounceButtonBuffer1[NO_OF_BUTTONS];   // two buffers for debouncing
static GPIO_PinState debounceButtonBuffer2[NO_OF_BUTTONS];
static GPIO_PinState buttonBuffer[NO_OF_BUTTONS];            // final result after debouncing
static uint32_t      counterForLongPress[NO_OF_BUTTONS];     // ticks held down
static uint8_t       pressedFlag[NO_OF_BUTTONS];             // event: new press
static uint8_t       longPressFlag[NO_OF_BUTTONS];           // event: held for LONG_PRESS_MS





void button_init(void)
{
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++)
    {
        // start from the real pin level: a button already held at power-up
        // is not reported as a new press or long press
        GPIO_PinState level = HAL_GPIO_ReadPin(buttons[i].port, buttons[i].pin);
        debounceButtonBuffer1[i] = level;
        debounceButtonBuffer2[i] = level;
        buttonBuffer[i]          = level;
        counterForLongPress[i]   = (level == BUTTON_IS_PRESSED) ? LONG_PRESS_TICKS : 0;
        pressedFlag[i]           = 0;
        longPressFlag[i]         = 0;
    }
}


/* Scheduler task, period = 1 tick (10 ms). A level counts only when two
 * consecutive readings agree, so contact bounce (< 10 ms) and single-sample
 * noise are ignored. */
void button_read(void)
{
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++)
    {
        debounceButtonBuffer2[i] = debounceButtonBuffer1[i];
        debounceButtonBuffer1[i] = HAL_GPIO_ReadPin(buttons[i].port, buttons[i].pin);

        if (debounceButtonBuffer1[i] == debounceButtonBuffer2[i])
        {
            GPIO_PinState previous = buttonBuffer[i];
            buttonBuffer[i] = debounceButtonBuffer1[i];
            if (buttonBuffer[i] == BUTTON_IS_PRESSED && previous != BUTTON_IS_PRESSED)
                pressedFlag[i] = 1;                         // released -> pressed
        }

        if (buttonBuffer[i] == BUTTON_IS_PRESSED)
        {
            if (counterForLongPress[i] < LONG_PRESS_TICKS)
            {
                counterForLongPress[i]++;
                if (counterForLongPress[i] == LONG_PRESS_TICKS)
                    longPressFlag[i] = 1;                   // raised once per hold
            }
        }
        else
        {
            counterForLongPress[i] = 0;
        }
    }
}


/* The flags are set by button_read() and cleared here. Both run as scheduler
 * tasks in the super loop, so no interrupt locking is needed. */
uint8_t isButtonPressed(uint8_t index)
{
    if (index >= NO_OF_BUTTONS || pressedFlag[index] == 0) return 0;
    pressedFlag[index] = 0;
    return 1;
}


uint8_t isButtonLongPressed(uint8_t index)
{
    if (index >= NO_OF_BUTTONS || longPressFlag[index] == 0) return 0;
    longPressFlag[index] = 0;
    return 1;
}


uint8_t isButtonHeld(uint8_t index)
{
    if (index >= NO_OF_BUTTONS) return 0;
    return (buttonBuffer[index] == BUTTON_IS_PRESSED);
}


void button_clear_events(void)
{
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++)
    {
        pressedFlag[i]   = 0;
        longPressFlag[i] = 0;
    }
}
