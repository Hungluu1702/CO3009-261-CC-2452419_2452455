#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <stdint.h>

#define SCH_MAX_TASKS 16U
#define SCH_TICK_MS 10U
#define SCH_INVALID_TASK_ID 0U

typedef void (*SCH_TaskFunction_t)(void);

/* Main context; callbacks must not block. Time unit: 10 ms ticks. */
void SCH_Init(void);
uint32_t SCH_Add_Task(SCH_TaskFunction_t task, uint32_t delay, uint32_t period);
uint8_t SCH_Delete_Task(uint32_t task_id);
void SCH_Dispatch_Tasks(void);

/* 10 ms timer ISR only: O(1), no callbacks. */
void SCH_Update(void);

#endif
