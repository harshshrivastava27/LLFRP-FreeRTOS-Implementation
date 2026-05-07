/*
 * llfrp_sched.h  –  Task 3: LLFRP scheduler (vScheduleLLFRCS)
 *
 * Implements Least Laxity First with Reduced Preemptions (LLFRP) as a
 * FreeRTOS task.  At each logical tick the scheduler:
 *   1. Processes arrivals (new job instances enter the ready queue).
 *   2. Applies the LLFRP decision (extension_time + threshold).
 *   3. Grants one tick of CPU to the chosen sensor task via task notification.
 *   4. Waits on xTickDoneSem for the sensor task to finish its quantum.
 * After one hyperperiod the scheduler prints a metrics summary and stops.
 */

#ifndef LLFRP_SCHED_H
#define LLFRP_SCHED_H

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "task_config.h"

/* Notification values sent from scheduler → sensor task */
#define NOTIFY_NEW_JOB   ( ( uint32_t ) 1 )   /* first tick of a new job   */
#define NOTIFY_CONTINUE  ( ( uint32_t ) 0 )   /* continuation of same job  */

/* Parameters bundle handed to vScheduleLLFRCS as pvParameters */
typedef struct {
    TaskHandle_t      sensor_handles[ NUM_SENSOR_TASKS ]; /* T1, T2, T3    */
    SemaphoreHandle_t xTickDoneSem;                        /* quantum-done   */
    int               threshold;                           /* LLFRP param    */
} LLFRCSParams;

/* FreeRTOS task function – pass a pointer to LLFRCSParams as pvParameters */
void vScheduleLLFRCS( void *pvParameters );

#endif /* LLFRP_SCHED_H */
