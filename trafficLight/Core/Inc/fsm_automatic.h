/* fsm_automatic.h - automatic mode: the two roads cycle by themselves
 *
 * Scheduler task, period 1 tick:   SCH_Add_Task(fsm_automatic_run, 0, 1);
 */
#ifndef INC_FSM_AUTOMATIC_H_
#define INC_FSM_AUTOMATIC_H_

void fsm_automatic_run(void);

#endif /* INC_FSM_AUTOMATIC_H_ */
