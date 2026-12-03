/* fsm_manual.h - manual mode: BTN_3 steps the lights through the safe sequence
 *
 * Scheduler task, period 1 tick:   SCH_Add_Task(fsm_manual_run, 0, 1);
 */
#ifndef INC_FSM_MANUAL_H_
#define INC_FSM_MANUAL_H_

void fsm_manual_run(void);

#endif /* INC_FSM_MANUAL_H_ */
