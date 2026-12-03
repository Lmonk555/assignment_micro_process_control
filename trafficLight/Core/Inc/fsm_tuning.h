/* fsm_tuning.h - timing adjustment mode: edit red, green and amber durations
 *
 * Scheduler task, period 1 tick:   SCH_Add_Task(fsm_tuning_run, 0, 1);
 */
#ifndef INC_FSM_TUNING_H_
#define INC_FSM_TUNING_H_

void fsm_tuning_run(void);

#endif /* INC_FSM_TUNING_H_ */
