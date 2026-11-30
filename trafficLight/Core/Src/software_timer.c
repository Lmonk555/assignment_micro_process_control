#include "software_timer.h"
#include "scheduler.h"          // TICK_MS





/* No HAL here, and no interrupt locking needed: timerRun() is a scheduler
 * task, so it runs in the super loop like the state machines that use it. */
static uint32_t timer_counter[NO_OF_TIMERS];				// ticks left, 0 = not running
static uint8_t  timer_flag[NO_OF_TIMERS];					// 1 = timed out





void setTimer(uint8_t index, uint32_t duration_ms)
{
    if (index >= NO_OF_TIMERS)
    	return;

    timer_counter[index] = (duration_ms + TICK_MS - 1) / TICK_MS;
    timer_flag[index]    = (timer_counter[index] == 0);		// 0 ms = already expired
}


void stopTimer(uint8_t index)
{
    if (index >= NO_OF_TIMERS)
    	return;

    timer_counter[index] = 0;
    timer_flag[index]    = 0;
}


uint8_t isTimerExpired(uint8_t index)
{
    if (index >= NO_OF_TIMERS)
    	return 0;

    return timer_flag[index];
}


/* Scheduler task, period = 1 tick */
void timerRun(void)
{
    for (uint8_t i = 0; i < NO_OF_TIMERS; i++)
    {
        if (timer_counter[i] > 0)
        {
            timer_counter[i]--;
            if (timer_counter[i] == 0) timer_flag[i] = 1;
        }
    }
}
