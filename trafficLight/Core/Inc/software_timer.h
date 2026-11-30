#ifndef INC_SOFTWARE_TIMER_H_
#define INC_SOFTWARE_TIMER_H_





#include <stdint.h>

#define NO_OF_TIMERS	4								// MUST BE ADJUSTED: number of timers the FSMs need

void	setTimer(uint8_t index, uint32_t duration_ms);	// (re)start, clears the flag
void	stopTimer(uint8_t index);						// cancel, clears the flag
uint8_t	isTimerExpired(uint8_t index);					// 1 = timed out (stay 1 until setTimer/stopTimer)
void	timerRun(void);





#endif /* INC_SOFTWARE_TIMER_H_ */
