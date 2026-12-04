#ifndef SCHM_H
#define SCHM_H

#include <stdint.h>
#include <stdbool.h>

typedef void (*SchM_TaskFuncType)(void);

/**
 * @brief Initialize the centralized cooperative scheduler.
 */
void SchM_Init(void);

/**
 * @brief Register a periodic task.
 * @param task_fn: Function pointer to execute periodically
 * @param period_ms: Execution period in milliseconds (0 = run every cycle)
 * @return true if registered, false if task table is full
 */
bool SchM_AddTask(SchM_TaskFuncType task_fn, uint32_t period_ms);

/**
 * @brief Execute due tasks based on Gpt_GetTimeElapsed(). Call inside while(1).
 */
void SchM_MainFunction(void);

#endif /* SCHM_H */
