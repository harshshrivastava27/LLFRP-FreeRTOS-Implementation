/*
 * task_config.h  –  G8 LLFRP Demo: configurable task parameters
 *
 * Modify these values to change the task set and LLFRP behaviour.
 * Format per task: phase, period, WCET, relative deadline (logical ticks).
 * Default values reproduce Table I of the LLFRP paper (Baid et al. 2014).
 */

#ifndef TASK_CONFIG_H
#define TASK_CONFIG_H

/* Number of periodic sensor tasks */
#define NUM_SENSOR_TASKS    3

/* T1 – Temperature reading
 *   period=4, wcet=1, deadline=4  →  U = 0.25  */
#define T1_PHASE     0
#define T1_PERIOD    4
#define T1_WCET      1
#define T1_DEADLINE  4

/* T2 – Pressure reading
 *   period=5, wcet=2, deadline=5  →  U = 0.40  */
#define T2_PHASE     0
#define T2_PERIOD    5
#define T2_WCET      2
#define T2_DEADLINE  5

/* T3 – Height reading
 *   period=20, wcet=7, deadline=20 →  U = 0.35  */
#define T3_PHASE     0
#define T3_PERIOD    20
#define T3_WCET      7
#define T3_DEADLINE  20

/* Total utilisation U = 0.25 + 0.40 + 0.35 = 1.00  (fully loaded) */

/* LLFRP preemption threshold (>= 1).
 * Higher value → fewer preemptions; 1 reproduces the paper's result. */
#define LLFRP_THRESHOLD     1

/* FreeRTOS task priorities */
#define SCHED_TASK_PRIORITY     ( configMAX_PRIORITIES - 1 )   /* 6 – highest */
#define SENSOR_TASK_PRIORITY    ( configMAX_PRIORITIES - 2 )   /* 5 */

/* Wall-clock delay added per logical tick (ms).
 * Makes output human-readable; increase if output scrolls too fast. */
#define TICK_WALL_MS    200

#endif /* TASK_CONFIG_H */
