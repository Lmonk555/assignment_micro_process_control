/* global.h - state and settings shared by the three state machines */
#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>

/* One variable, `status`, holds the state of the whole system. Each FSM only
 * acts on its own states, and a mode change is just one FSM writing the
 * *_INIT state of the next mode:  AUTO -> MANUAL -> TUNING -> AUTO.
 * No state has both roads red: every phase has exactly one road with the
 * right of way (green or amber) and the other one red. */
typedef enum
{
    /* automatic mode (road 1 = R1, road 2 = R2; G = green, A = amber) */
    AUTO_INIT,          // restart the cycle with the saved durations
    AUTO_R1G,           // R1 green, R2 red
    AUTO_R1A,           // R1 amber, R2 red
    AUTO_R2G,           // R1 red, R2 green
    AUTO_R2A,           // R1 red, R2 amber
    /* manual mode: the same four phases, advanced by hand */
    MAN_INIT,           // take over the phase the lights are showing
    MAN_R1G,
    MAN_R1A,
    MAN_R2G,
    MAN_R2A,
    /* timing adjustment mode */
    TUNE_INIT,          // edit copies loaded, the lights start blinking
    TUNE_RED,           // editing the red duration
    TUNE_GREEN,         // editing the green duration
    TUNE_AMBER,         // editing the amber duration
    TUNE_WARN           // the values were corrected by the system; message shown
} SystemState;

extern SystemState status;

/* Durations in seconds, DURATION_MIN..DURATION_MAX. They are only ever
 * changed by the tuning mode, which corrects the values so that
 *     time_red == time_green + time_amber
 * always holds: a road is red exactly while the other road is green + amber,
 * so there is never a moment with both roads red. */
#define DURATION_MIN    1
#define DURATION_MAX    99
extern uint8_t time_red;
extern uint8_t time_green;
extern uint8_t time_amber;

/* Software timer indexes (software_timer.h has NO_OF_TIMERS = 4) */
#define TIMER_PHASE     0           // 1 s tick: automatic countdown, display refresh in manual mode
#define TIMER_REPEAT    1           // auto-repeat of the increase/decrease buttons
#define TIMER_MSG       2           // how long the warning stays
#define TIMER_BLINK     3           // blinking of the light being edited in the tuning mode

/* LCD row 1: mode label, temperature and humidity, e.g. "AUTO T25.3C H60%" */
void global_show_env(const char *label);

#endif /* INC_GLOBAL_H_ */
