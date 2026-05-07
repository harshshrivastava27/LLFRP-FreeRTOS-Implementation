/*
 * main_llfrp.c  –  G8 LLF_RCS: FreeRTOS application for LLFRP demo
 *
 * Creates three periodic real-time tasks (T1, T2, T3) and one LLFRP
 * scheduler task.  The scheduler drives the periodic tasks tick-by-tick
 * using the LLFRP algorithm (vScheduleLLFRCS).
 *
 * Each periodic task simply prints its task ID and the current FreeRTOS
 * tick count, demonstrating that the LLFRP scheduler correctly controls
 * which task runs at each logical time unit.
 *
 * Control flow per logical tick:
 *   Scheduler → xTaskNotify(chosen task, NEW_JOB or CONTINUE)
 *   Chosen task wakes, prints output, delays TICK_WALL_MS, gives xTickDoneSem
 *   Scheduler unblocks → next tick decision
 */

#include <stdio.h>

/* FreeRTOS includes – must come before application headers */
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "task_config.h"
#include "llfrp_sched.h"
#include "console.h"

/* ------------------------------------------------------------------ */
/*  Shared objects                                                     */
/* ------------------------------------------------------------------ */
static SemaphoreHandle_t xTickDoneSem;

static TaskHandle_t xTask1Handle;
static TaskHandle_t xTask2Handle;
static TaskHandle_t xTask3Handle;

static LLFRCSParams xSchedParams;

/* ------------------------------------------------------------------ */
/*  Periodic task parameters                                           */
/* ------------------------------------------------------------------ */
typedef struct {
    int         task_id;
    int         period;
    int         wcet;
    int         deadline;
} PeriodicTaskCfg;

static const PeriodicTaskCfg xCfg1 = { 1, T1_PERIOD, T1_WCET, T1_DEADLINE };
static const PeriodicTaskCfg xCfg2 = { 2, T2_PERIOD, T2_WCET, T2_DEADLINE };
static const PeriodicTaskCfg xCfg3 = { 3, T3_PERIOD, T3_WCET, T3_DEADLINE };

/* ------------------------------------------------------------------ */
/*  Generic periodic task body                                         */
/*                                                                     */
/*  Waits for a notification from the LLFRP scheduler.                 */
/*  NOTIFY_NEW_JOB  (1) : first tick of a new job instance            */
/*  NOTIFY_CONTINUE (0) : continuation tick of the same job           */
/* ------------------------------------------------------------------ */
static void vPeriodicTask( void *pvParameters )
{
    const PeriodicTaskCfg *cfg = (const PeriodicTaskCfg *)pvParameters;

    for( ;; )
    {
        uint32_t ulNotif = 0;

        /* Block until the LLFRP scheduler grants this task a CPU quantum */
        xTaskNotifyWait( 0x00, 0xFFFFFFFF, &ulNotif, portMAX_DELAY );

        TickType_t now = xTaskGetTickCount();

        if( ulNotif == NOTIFY_NEW_JOB )
        {
            console_print( "[Tick %5u]  T%d  (period=%d, wcet=%d, dl=%d)"
                           "  -- new job\n",
                           ( unsigned ) now,
                           cfg->task_id, cfg->period,
                           cfg->wcet, cfg->deadline );
        }
        else
        {
            console_print( "[Tick %5u]  T%d  (period=%d, wcet=%d, dl=%d)"
                           "  -- continuing\n",
                           ( unsigned ) now,
                           cfg->task_id, cfg->period,
                           cfg->wcet, cfg->deadline );
        }

        /* Simulate one tick of execution time */
        vTaskDelay( pdMS_TO_TICKS( TICK_WALL_MS ) );

        /* Signal scheduler: this quantum is done */
        xSemaphoreGive( xTickDoneSem );
    }
}

/* ------------------------------------------------------------------ */
/*  main_llfrp  –  entry point called from main()                     */
/* ------------------------------------------------------------------ */
void main_llfrp( void )
{
    xTickDoneSem = xSemaphoreCreateBinary();
    configASSERT( xTickDoneSem );

    /* Create the three periodic tasks */
    xTaskCreate( vPeriodicTask, "T1", configMINIMAL_STACK_SIZE * 4,
                 ( void * ) &xCfg1, SENSOR_TASK_PRIORITY, &xTask1Handle );

    xTaskCreate( vPeriodicTask, "T2", configMINIMAL_STACK_SIZE * 4,
                 ( void * ) &xCfg2, SENSOR_TASK_PRIORITY, &xTask2Handle );

    xTaskCreate( vPeriodicTask, "T3", configMINIMAL_STACK_SIZE * 4,
                 ( void * ) &xCfg3, SENSOR_TASK_PRIORITY, &xTask3Handle );

    configASSERT( xTask1Handle );
    configASSERT( xTask2Handle );
    configASSERT( xTask3Handle );

    /* Wire up the scheduler parameters */
    xSchedParams.sensor_handles[ 0 ] = xTask1Handle;
    xSchedParams.sensor_handles[ 1 ] = xTask2Handle;
    xSchedParams.sensor_handles[ 2 ] = xTask3Handle;
    xSchedParams.xTickDoneSem        = xTickDoneSem;
    xSchedParams.threshold           = LLFRP_THRESHOLD;

    /* Create the LLFRP scheduler task at highest priority */
    xTaskCreate( vScheduleLLFRCS, "LLFRPSched",
                 configMINIMAL_STACK_SIZE * 8,
                 ( void * ) &xSchedParams,
                 SCHED_TASK_PRIORITY, NULL );

    printf( "\n========================================================\n" );
    printf( "  G8  –  LLF_RCS (LLFRP) on FreeRTOS POSIX Simulator\n"      );
    printf( "  T1: period=%d  wcet=%d  deadline=%d\n",
            T1_PERIOD, T1_WCET, T1_DEADLINE );
    printf( "  T2: period=%d  wcet=%d  deadline=%d\n",
            T2_PERIOD, T2_WCET, T2_DEADLINE );
    printf( "  T3: period=%d  wcet=%d  deadline=%d\n",
            T3_PERIOD, T3_WCET, T3_DEADLINE );
    printf( "  LLFRP threshold = %d  |  Wall time/tick = %d ms\n",
            LLFRP_THRESHOLD, TICK_WALL_MS );
    printf( "========================================================\n\n" );

    /* Hand control to the FreeRTOS scheduler – never returns */
    vTaskStartScheduler();

    for( ;; );
}
