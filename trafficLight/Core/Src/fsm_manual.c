#include <stdio.h>
#include "fsm_manual.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"

/* Manual mode takes over the phase the lights were showing and walks through
 * the same four phases as the automatic cycle, one step per BTN_3 press:
 *      R1 green -> R1 amber -> R2 green -> R2 amber -> R1 green ...
 * Every phase has exactly one road with the right of way, so there is never a
 * state with both roads red or both green. There is no "previous" button on
 * purpose: going back would turn a green road straight to red. */

static const char *name(TrafficColor c)
{
    switch (c)
    {
        case GREEN: return "GRN";
        case AMBER: return "AMB";
        case RED:   return "RED";
        default:    return "OFF";
    }
}


static void show(void)
{
    char line[LCD_COLS + 1];
    lcd_clear();
    snprintf(line, sizeof(line), "R1:%s R2:%s", name(traffic_get(1)), name(traffic_get(2)));
    lcd_print(0, 0, line);
    global_show_env("MAN");
}


static void step(void)                  // BTN_3: next phase
{
    switch (status)
    {
        case MAN_R1G: traffic_set(1, AMBER);                          status = MAN_R1A; break;
        case MAN_R1A: traffic_set(1, RED);   traffic_set(2, GREEN);   status = MAN_R2G; break;
        case MAN_R2G: traffic_set(2, AMBER);                          status = MAN_R2A; break;
        case MAN_R2A: traffic_set(2, RED);   traffic_set(1, GREEN);   status = MAN_R1G; break;
        default: break;
    }
}


void fsm_manual_run(void)
{
    switch (status)
    {
        case MAN_INIT:                  // entered from the automatic mode: the lights do not change
            button_clear_events();
            stopTimer(TIMER_REPEAT);
            stopTimer(TIMER_MSG);
            stopTimer(TIMER_BLINK);
            if      (traffic_get(1) == GREEN) status = MAN_R1G;
            else if (traffic_get(1) == AMBER) status = MAN_R1A;
            else if (traffic_get(2) == GREEN) status = MAN_R2G;
            else if (traffic_get(2) == AMBER) status = MAN_R2A;
            else                                                // guard: lights were not in a known phase
            {
                traffic_set(2, RED);  traffic_set(1, GREEN);
                status = MAN_R1G;
            }
            setTimer(TIMER_PHASE, 1000);        // 1 s refresh of the temperature line
            show();
            break;

        case MAN_R1G:
        case MAN_R1A:
        case MAN_R2G:
        case MAN_R2A:
            if (isButtonPressed(0)) { status = TUNE_INIT; break; }  // BTN_1: go to the timing mode
            if (isButtonPressed(2)) { step(); show(); }             // BTN_3: next phase
            if (isTimerExpired(TIMER_PHASE))
            {
                setTimer(TIMER_PHASE, 1000);
                show();
            }
            break;

        default:
            break;
    }
}
