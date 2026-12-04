#include "SchM.h"
#include "../mcal/Gpt.h"
#include <stddef.h>

#define SCHM_MAX_TASKS 8U

typedef struct {
    SchM_TaskFuncType fn;
    uint32_t period_ms;
    uint32_t last_run_tick;
} SchM_TaskEntryType;

static SchM_TaskEntryType schm_tasks[SCHM_MAX_TASKS];
static uint8_t schm_task_count = 0U;

void SchM_Init(void)
{
    schm_task_count = 0U;
    for (uint8_t i = 0U; i < SCHM_MAX_TASKS; i++) {
        schm_tasks[i].fn = NULL;
        schm_tasks[i].period_ms = 0U;
        schm_tasks[i].last_run_tick = 0U;
    }
}

bool SchM_AddTask(SchM_TaskFuncType task_fn, uint32_t period_ms)
{
    if (task_fn == NULL || schm_task_count >= SCHM_MAX_TASKS) {
        return false;
    }

    schm_tasks[schm_task_count].fn = task_fn;
    schm_tasks[schm_task_count].period_ms = period_ms;
    schm_tasks[schm_task_count].last_run_tick = Gpt_GetTimeElapsed();
    schm_task_count++;
    return true;
}

void SchM_MainFunction(void)
{
    uint32_t now = Gpt_GetTimeElapsed();

    for (uint8_t i = 0U; i < schm_task_count; i++) {
        if (schm_tasks[i].fn == NULL) {
            continue;
        }
        uint32_t period = schm_tasks[i].period_ms;
        if (period == 0U) {
            schm_tasks[i].fn();
        } else {
            uint32_t elapsed = now - schm_tasks[i].last_run_tick;
            if (elapsed >= period) {
                /* Preserve phase if within 2 periods; otherwise resync to avoid burst catch-up */
                if (elapsed >= (period * 2U)) {
                    schm_tasks[i].last_run_tick = now;
                } else {
                    schm_tasks[i].last_run_tick += period;
                }
                schm_tasks[i].fn();
            }
        }
    }
}
