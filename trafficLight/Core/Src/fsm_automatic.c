#include <stdio.h>
#include "fsm_automatic.h"
#include "global.h"
#include "software_timer.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"

/* Cycle:  R1 green -> R1 amber -> R2 green -> R2 amber -> repeat.
 * A road is red exactly while the other one is green + amber, which is
 * time_red seconds, so there is never a phase with both roads red.
 * Time advances once per second (TIMER_PHASE), with the Lab 3 countdown logic. */
static int stateRem = 0;                // seconds left in the current phase
static int rem1 = 0, rem2 = 0;          // seconds until road 1 / road 2 changes colour


static void show(void)
{
    char c1 = 'R', c2 = 'R';
    switch (status)
    {
        case AUTO_R1G: c1 = 'G'; break;
        case AUTO_R1A: c1 = 'A'; break;
        case AUTO_R2G: c2 = 'G'; break;
        case AUTO_R2A: c2 = 'A'; break;
        default: break;
    }
    char line[LCD_COLS + 1];
    lcd_clear();
    snprintf(line, sizeof(line), "R1:%c%02d R2:%c%02d", c1, rem1, c2, rem2);
    lcd_print(0, 0, line);
    global_show_env("AUTO");
}


/* Enter a phase: set the lights and the countdowns. The road that is leaving
 * green/amber is always set before the road that is getting green. */
static void enter(SystemState s)
{
    int redTime = time_green + time_amber;      // = time_red once the tuning mode has corrected the values

    status = s;
    switch (s)
    {
        case AUTO_R1G:
            traffic_set(2, RED);  traffic_set(1, GREEN);
            stateRem = time_green;  rem1 = time_green;  rem2 = redTime;
            break;
        case AUTO_R1A:
            traffic_set(1, AMBER);
            stateRem = time_amber;  rem1 = time_amber;
            break;
        case AUTO_R2G:
            traffic_set(1, RED);  traffic_set(2, GREEN);
            stateRem = time_green;  rem2 = time_green;  rem1 = redTime;
            break;
        case AUTO_R2A:
            traffic_set(2, AMBER);
            stateRem = time_amber;  rem2 = time_amber;
            break;
        default:
            break;
    }
}


static void tick(void)                  // once per second
{
    if (rem1 > 0) rem1--;
    if (rem2 > 0) rem2--;
    if (--stateRem <= 0)
    {
        switch (status)
        {
            case AUTO_R1G: enter(AUTO_R1A); break;
            case AUTO_R1A: enter(AUTO_R2G); break;
            case AUTO_R2G: enter(AUTO_R2A); break;
            case AUTO_R2A: enter(AUTO_R1G); break;
            default: break;
        }
    }
    show();
}


void fsm_automatic_run(void)
{
    switch (status)
    {
        case AUTO_INIT:                 // entered at power-up and from the tuning mode
            button_clear_events();      // drop presses that belonged to another mode
            stopTimer(TIMER_REPEAT);
            stopTimer(TIMER_MSG);
            stopTimer(TIMER_BLINK);
            enter(AUTO_R1G);            // the cycle starts: R1 green, R2 red
            setTimer(TIMER_PHASE, 1000);
            show();
            break;

        case AUTO_R1G:
        case AUTO_R1A:
        case AUTO_R2G:
        case AUTO_R2A:
            if (isButtonPressed(0)) { status = MAN_INIT; break; }   // BTN_1: go to manual mode, lights stay as they are
            if (isTimerExpired(TIMER_PHASE))
            {
                setTimer(TIMER_PHASE, 1000);
                tick();
            }
            break;

        default:
            break;
    }
}
