/* scheduler.h - cooperative scheduler
 *
 * fetching from Lab 4
 * source codes are provided in report of the lab session
*/
#ifndef INC_SCHEDULER_H_
#define INC_SCHEDULER_H_





#include <stdint.h>



// MUST BE ADJUSTED FOR EACH NEW PROJECT
#define SCH_MAX_TASKS   20
#define NO_TASK_ID      0
#define TICK_MS         10		// timer interrupt period in ms (TIM2)

#define RETURN_NORMAL   1		// SCH_Delete_Task: task found and deleted
#define RETURN_ERROR    0		// SCH_Delete_Task: no task with that ID

// error codes
#define ERROR_SCH_TOO_MANY_TASKS        1
#define ERROR_SCH_CANNOT_DELETE_TASK    2
extern uint8_t Error_code_G;



void     SCH_Init(void);
void     SCH_Update(void);
void     SCH_Dispatch_Tasks(void);
uint32_t SCH_Add_Task(void (*pFunction)(), uint32_t DELAY, uint32_t PERIOD);
uint8_t  SCH_Delete_Task(uint32_t taskID);
void     SCH_Go_To_Sleep(void);

uint32_t get_time(void);		// for debugging demo: time since start in ms





#endif /* INC_SCHEDULER_H_ */
