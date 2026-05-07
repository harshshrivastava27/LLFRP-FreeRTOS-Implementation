/*
 * llfrp_task.h  –  Periodic real-time task descriptor
 *
 * Named llfrp_task.h (not task.h) to avoid shadowing FreeRTOS's task.h.
 */

#ifndef LLFRP_TASK_H
#define LLFRP_TASK_H

typedef struct {
    int task_id;    /* 1-based                     */
    int phase;      /* first release time           */
    int period;
    int wcet;       /* worst-case execution time    */
    int deadline;   /* relative deadline            */
} LLFTask;

#endif /* LLFRP_TASK_H */
