#include <stdio.h>
#include "fsm_tuning.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"

/* Same idea as Lab 3: tempValue is the value being edited; it is copied from
 * the edit copy when a light is selected and stored back on "confirm".
 *
 *   BTN_3 = increase, BTN_4 = decrease (1..99, wrapping, auto-repeat when held)
 *   BTN_2 = confirm this light and go on:  RED -> GREEN -> AMBER
 *   BTN_1 = cancel, back to the automatic mode, nothing is changed
 *
 * While editing, the pair of traffic lights blinks (2 Hz) the colour of the light
 * being edited: amber blinks on both roads together, red and green blink on the
 * two roads in turn, so the roads are never both red or both green.
 *
 * After the amber value is confirmed the system fixes the values itself, so
 * that red = green + amber (a road is red exactly while the other road is
 * green + amber, which means no phase with both roads red):
 *     gap = red - green - amber
 *     gap == 0 : nothing to do, no warning
 *     gap  < 0 : red is raised to green + amber                     (warning)
 *     gap  > 0 : red is kept, green is extended by the gap          (warning)
 * Raising red above 99 is impossible, so then red = 99 and green gives way.
 * A warning with the corrected values is shown for 2 s, then they are applied. */
#define AUTO_REPEAT_MS  500
#define WARN_SHOW_MS    2000
#define BLINK_MS        250

typedef enum { FIX_NONE, FIX_RED_RAISED, FIX_GREEN_EXTENDED, FIX_CAPPED } Fix;

static uint8_t new_red, new_green, new_amber;   // edit copies; time_* stay untouched until applied
static int tempValue = 0;                       // value of the light being edited
static int repeat_dir = 0;                      // +1 / -1 while BTN_3 / BTN_4 is held after 1 s, else 0
static uint8_t blink_phase = 0;                 // which half of the 500 ms blink period
static TrafficColor blink_colour = RED;         // colour of the light being edited


/* Show the current half of the blink pattern. The road that goes dark is set
 * first, so there is never a moment with both roads red or both green. */
static void blink_apply(void)
{
    if (blink_colour == AMBER)                  // amber: both roads together
    {
        traffic_set(1, blink_phase ? OFF : AMBER);
        traffic_set(2, blink_phase ? OFF : AMBER);
    }
    else if (blink_phase == 0)                  // red / green: road 1 lit, road 2 dark ...
    {
        traffic_set(2, OFF);
        traffic_set(1, blink_colour);
    }
    else                                        // ... then road 2 lit, road 1 dark
    {
        traffic_set(1, OFF);
        traffic_set(2, blink_colour);
    }
}


static void blink(void)                         // called from every tuning state
{
    if (isTimerExpired(TIMER_BLINK))
    {
        setTimer(TIMER_BLINK, BLINK_MS);
        blink_phase = !blink_phase;
        blink_apply();
    }
}


static void show(void)
{
    char line[LCD_COLS + 1];
    const char *light = (status == TUNE_RED) ? "RED" : (status == TUNE_GREEN) ? "GREEN" : "AMBER";
    int r = new_red, g = new_green, a = new_amber;
    if      (status == TUNE_RED)   r = tempValue;
    else if (status == TUNE_GREEN) g = tempValue;
    else                           a = tempValue;

    lcd_clear();
    snprintf(line, sizeof(line), "SET %-5s %2d", light, tempValue);
    lcd_print(0, 0, line);
    snprintf(line, sizeof(line), "R%02d G%02d A%02d g%d", r, g, a, r - g - a);   // g = gap, the system corrects it unless 0
    lcd_print(1, 0, line);
}


static Fix fix_values(void)
{
    int gap = new_red - new_green - new_amber;
    if (gap == 0) return FIX_NONE;
    if (gap > 0)                                // red is kept, the gap goes to green
    {
        new_green = (uint8_t)(new_red - new_amber);
        return FIX_GREEN_EXTENDED;
    }
    if (new_green + new_amber <= DURATION_MAX)  // gap < 0: red becomes green + amber
    {
        new_red = (uint8_t)(new_green + new_amber);
        return FIX_RED_RAISED;
    }
    if (new_amber > DURATION_MAX - 1) new_amber = DURATION_MAX - 1;   // green needs at least 1 s
    new_green = (uint8_t)(DURATION_MAX - new_amber);                   // red cannot exceed 99
    new_red   = DURATION_MAX;
    return FIX_CAPPED;
}


static void show_warning(Fix f)
{
    char line[LCD_COLS + 1];
    status = TUNE_WARN;
    repeat_dir = 0;
    stopTimer(TIMER_REPEAT);
    setTimer(TIMER_MSG, WARN_SHOW_MS);
    lcd_clear();
    if (f == FIX_RED_RAISED)
    {
        lcd_print(0, 0, "RED < GRN + AMB");
        snprintf(line, sizeof(line), "RED set to %d", new_red);
    }
    else if (f == FIX_GREEN_EXTENDED)
    {
        lcd_print(0, 0, "RED > GRN + AMB");
        snprintf(line, sizeof(line), "GREEN set to %d", new_green);
    }
    else
    {
        lcd_print(0, 0, "GRN + AMB > 99");
        snprintf(line, sizeof(line), "R%02d G%02d A%02d", new_red, new_green, new_amber);
    }
    lcd_print(1, 0, line);
}


static void apply(void)                         // the corrected values become the active ones
{
    time_red   = new_red;
    time_green = new_green;
    time_amber = new_amber;
    status = AUTO_INIT;                         // restart the automatic mode with them
}


static void load(SystemState s)                 // select a light: tempValue = its edit copy
{
    status = s;
    tempValue = (s == TUNE_RED) ? new_red : (s == TUNE_GREEN) ? new_green : new_amber;
    blink_colour = (s == TUNE_RED) ? RED : (s == TUNE_GREEN) ? GREEN : AMBER;   // the lights follow the selection at once
    blink_apply();
    repeat_dir = 0;
    stopTimer(TIMER_REPEAT);
    show();
}


static void change(int dir)
{
    tempValue += dir;
    if (tempValue > DURATION_MAX) tempValue = DURATION_MIN;     // wrap like Lab 3 (99 -> 1)
    if (tempValue < DURATION_MIN) tempValue = DURATION_MAX;     // and 1 -> 99
    show();
}


static void edit_value(void)                    // BTN_3 / BTN_4 with auto-repeat after a 1 s hold
{
    if (isButtonPressed(2)) change(+1);
    if (isButtonPressed(3)) change(-1);

    if (isButtonLongPressed(2)) { repeat_dir = +1; setTimer(TIMER_REPEAT, AUTO_REPEAT_MS); }
    if (isButtonLongPressed(3)) { repeat_dir = -1; setTimer(TIMER_REPEAT, AUTO_REPEAT_MS); }

    if (repeat_dir != 0)
    {
        if (!isButtonHeld(repeat_dir > 0 ? 2 : 3))
        {
            repeat_dir = 0;                                     // released: stop repeating
        }
        else if (isTimerExpired(TIMER_REPEAT))
        {
            setTimer(TIMER_REPEAT, AUTO_REPEAT_MS);
            change(repeat_dir);
        }
    }
}


static void confirm(void)                       // BTN_2
{
    switch (status)
    {
        case TUNE_RED:
            new_red = (uint8_t)tempValue;
            load(TUNE_GREEN);
            break;
        case TUNE_GREEN:
            new_green = (uint8_t)tempValue;
            load(TUNE_AMBER);
            break;
        case TUNE_AMBER:
        {
            new_amber = (uint8_t)tempValue;
            Fix f = fix_values();
            if (f == FIX_NONE) apply();         // already consistent: no warning
            else               show_warning(f);
            break;
        }
        default:
            break;
    }
}


void fsm_tuning_run(void)
{
    switch (status)
    {
        case TUNE_INIT:                         // entered from the manual mode
            button_clear_events();
            stopTimer(TIMER_PHASE);
            stopTimer(TIMER_MSG);
            blink_phase = 0;
            setTimer(TIMER_BLINK, BLINK_MS);    // the lights start blinking red (load() below)
            new_red = time_red;  new_green = time_green;  new_amber = time_amber;
            load(TUNE_RED);
            break;

        case TUNE_RED:
        case TUNE_GREEN:
        case TUNE_AMBER:
            blink();
            if (isButtonPressed(0)) { status = AUTO_INIT; break; }  // BTN_1: cancel, nothing was changed
            edit_value();
            if (isButtonPressed(1)) confirm();                      // BTN_2: confirm
            break;

        case TUNE_WARN:
            blink();
            if (isButtonPressed(0)) { status = AUTO_INIT; break; }  // BTN_1: cancel, the corrected values are dropped
            if (isTimerExpired(TIMER_MSG)) apply();                 // message over: use the corrected values
            break;

        default:
            break;
    }
}
