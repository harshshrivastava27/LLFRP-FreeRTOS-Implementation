/*
 * llfrp_sched.c  –  Task 3: LLFRP scheduler implementation
 *
 * Reference: Baid, Subramanya & Raveendran, "LLFRP: An Energy Efficient
 * Variant of LLF with Reduced Pre-emptions for Real-Time Systems",
 * GSTF JoC, Vol. 3 No. 4, April 2014.
 *
 * Ported from the ADT simulator (scheduler_llfrp.c) to run as a FreeRTOS
 * task on the POSIX simulator.  Control flow per logical tick:
 *
 *   Scheduler (high priority, running):
 *     ① process arrivals
 *     ② LLFRP decision  (extension_time / threshold)
 *     ③ xTaskNotify(chosen_task, NEW_JOB or CONTINUE)
 *     ④ xSemaphoreTake(xTickDoneSem)   ← blocks here
 *
 *   Sensor task (lower priority, now runnable):
 *     ⑤ xTaskNotifyWait(...)            ← wakes up
 *     ⑥ read sensor / print / delay
 *     ⑦ xSemaphoreGive(xTickDoneSem)
 *
 *   Scheduler unblocks → next tick.
 */

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "llfrp_sched.h"
#include "llfrp_task.h"
#include "llfrp_job.h"
#include "llfrp_rq.h"
#include "llfrp_dq.h"
#include "llfrp_utils.h"
#include "task_config.h"

/* ------------------------------------------------------------------ */
/*  extension_time()  –  paper Section III, eq. for max safe deferral */
/* ------------------------------------------------------------------ */
static int extension_time( const LLFJob *cur, const LLFReadyQ *rq, int t )
{
    LLFDeadlineQ dq;
    dq_init( &dq );

    /* Collect ready jobs whose absolute deadline <= cur's deadline */
    for( LLFJob *j = rq->head; j; j = j->next )
        if( j->abs_deadline <= cur->abs_deadline )
            dq_insert( &dq, j );

    if( dq.count == 0 ) {
        dq_destroy( &dq );
        return INT_MAX;
    }

    long long min_ext = LLONG_MAX;

    for( int i = 0; i < dq.count; i++ ) {
        LLFJob   *ji      = dq.items[ i ];
        long long slack_i = ji->abs_deadline - t - ji->remaining;

        long long cum_work = 0;
        for( int k = 0; k < i; k++ ) {
            LLFJob   *jk    = dq.items[ k ];
            long long extra =
                llfrp_ceil_div( ji->abs_deadline - jk->abs_deadline,
                                jk->period ) * (long long)jk->wcet;
            cum_work += jk->remaining + extra;
        }

        long long candidate = slack_i - cum_work;
        if( candidate < min_ext ) min_ext = candidate;
    }

    dq_destroy( &dq );

    if( min_ext < 0 )       min_ext = 0;
    if( min_ext > INT_MAX ) min_ext = INT_MAX;
    return (int)min_ext;
}

/* ------------------------------------------------------------------ */
/*  Metrics bookkeeping                                                */
/* ------------------------------------------------------------------ */
typedef struct {
    long long decision_points;
    long long ctx_voluntary;
    long long ctx_involuntary;
    long long preemptions;
    long long cache_impacts;
    long long busy_ticks;
    long long idle_ticks;
    long long missed_deadlines;
} Metrics;

static void metrics_init( Metrics *m )
{
    m->decision_points  = 0;
    m->ctx_voluntary    = 0;
    m->ctx_involuntary  = 0;
    m->preemptions      = 0;
    m->cache_impacts    = 0;
    m->busy_ticks       = 0;
    m->idle_ticks       = 0;
    m->missed_deadlines = 0;
}

static void metrics_print( const Metrics *m, long long H,
                            const LLFTask *tasks, int n )
{
    printf( "\n=========================================================\n" );
    printf( "  LLFRP Schedule Metrics  (hyperperiod = %lld ticks)\n", H );
    printf( "=========================================================\n" );
    printf( "A. Decision points          : %lld\n", m->decision_points );
    printf( "B. Context switches (total) : %lld\n",
            m->ctx_voluntary + m->ctx_involuntary );
    printf( "   - voluntary  (completion): %lld\n", m->ctx_voluntary );
    printf( "   - involuntary(preemption): %lld\n", m->ctx_involuntary );
    printf( "C. Preemptions              : %lld\n", m->preemptions );
    printf( "D. Cache impact points      : %lld\n", m->cache_impacts );
    printf( "H. CPU utilization          : %.4f  (%lld busy / %lld ticks)\n",
            H ? (double)m->busy_ticks / (double)H : 0.0,
            m->busy_ticks, H );
    printf( "   Deadline misses          : %lld\n", m->missed_deadlines );

    /* ---- Energy model (paper eqs. 4-8) ---- */
    const double E_TICK     = 1.00;
    const double E_DECISION = 0.05;
    const double E_PREEMPT  = 0.50;
    const double E_CACHE    = 0.20;

    long long total_work = 0;
    for( int i = 0; i < n; i++ )
        if( tasks[i].period )
            total_work += (long long)tasks[i].wcet * ( H / tasks[i].period );

    double e_jobs    = total_work           * E_TICK;
    double e_dec     = m->decision_points   * E_DECISION;
    double e_preempt = m->preemptions       * E_PREEMPT;
    double e_cache   = m->cache_impacts     * E_CACHE;
    double e_total   = e_jobs + e_dec + e_preempt + e_cache;
    double e_unprod  = e_dec + e_preempt + e_cache;

    printf( "\n=== Energy (paper eqs. 4-8, normalised units) ===\n" );
    printf( "E_JOBS      : %10.3f\n", e_jobs );
    printf( "E_DECISION  : %10.3f\n", e_dec );
    printf( "E_PREEMPT   : %10.3f\n", e_preempt );
    printf( "E_CACHE     : %10.3f\n", e_cache );
    printf( "E_TOTAL_DYN : %10.3f\n", e_total );
    printf( "%% Unproductive : %.2f%%\n",
            e_total > 0 ? 100.0 * e_unprod / e_total : 0.0 );
}

/* ------------------------------------------------------------------ */
/*  vScheduleLLFRCS  –  LLFRP scheduler task (Task 3)                 */
/* ------------------------------------------------------------------ */
void vScheduleLLFRCS( void *pvParameters )
{
    LLFRCSParams *p = (LLFRCSParams *)pvParameters;

    /* Static task set from task_config.h */
    LLFTask tasks[ NUM_SENSOR_TASKS ] = {
        { 1, T1_PHASE, T1_PERIOD, T1_WCET, T1_DEADLINE },
        { 2, T2_PHASE, T2_PERIOD, T2_WCET, T2_DEADLINE },
        { 3, T3_PHASE, T3_PERIOD, T3_WCET, T3_DEADLINE },
    };

    /* Hyperperiod */
    long long H = llfrp_lcm( llfrp_lcm( T1_PERIOD, T2_PERIOD ), T3_PERIOD );

    printf( "\n[LLFRP] Starting scheduler  hyperperiod=%lld  threshold=%d\n",
            H, p->threshold );
    printf( "Task set: T1(p=%d,c=%d,d=%d)  T2(p=%d,c=%d,d=%d)  "
            "T3(p=%d,c=%d,d=%d)\n",
            T1_PERIOD, T1_WCET, T1_DEADLINE,
            T2_PERIOD, T2_WCET, T2_DEADLINE,
            T3_PERIOD, T3_WCET, T3_DEADLINE );
    printf( "\n%-5s  %-10s  %-6s  %s\n", "Tick", "Running", "Laxity", "Note" );
    printf( "-----  ----------  ------  --------------------\n" );

    LLFReadyQ rq;
    lrq_init( &rq );

    int next_release[ NUM_SENSOR_TASKS ];
    int instance_no [ NUM_SENSOR_TASKS ];
    for( int i = 0; i < NUM_SENSOR_TASKS; i++ ) {
        next_release[ i ] = tasks[ i ].phase;
        instance_no [ i ] = 0;
    }

    LLFJob *current     = NULL;
    int     prev_tid    = -1;
    int     ext_rem     = 0;
    int     in_ext      = 0;
    int     next_jid    = 0;
    Metrics M;
    metrics_init( &M );

    for( long long t = 0; t < H; t++ ) {

        /* (1) Arrivals ------------------------------------------------ */
        int had_arrival = 0;
        for( int i = 0; i < NUM_SENSOR_TASKS; i++ ) {
            if( next_release[ i ] == (int)t ) {
                instance_no[ i ]++;
                next_jid++;
                LLFJob *j = llfjob_create(
                    next_jid, tasks[ i ].task_id, instance_no[ i ],
                    (int)t, (int)t + tasks[ i ].deadline,
                    tasks[ i ].period, tasks[ i ].wcet );
                lrq_insert( &rq, j, (int)t );
                next_release[ i ] += tasks[ i ].period;
                had_arrival = 1;
            }
        }

        /* (2) Decision-point detection -------------------------------- */
        int dec_point    = ( had_arrival || current == NULL );
        int head_prom    = 0;
        int laxity_tie   = 0;

        if( current && !lrq_empty( &rq ) ) {
            LLFJob *top  = lrq_peek( &rq );
            int la_cur   = llfjob_laxity( current, (int)t );
            int la_top   = llfjob_laxity( top,     (int)t );
            if( la_top <  la_cur ) head_prom  = 1;
            if( la_top == la_cur ) laxity_tie = 1;
            if( head_prom || laxity_tie ) dec_point = 1;
        }

        int def_fire = ( in_ext && ext_rem == 0 );
        if( def_fire ) dec_point = 1;
        if( dec_point ) M.decision_points++;

        /* (3) LLFRP scheduling decision -------------------------------- */
        const char *note = "";

        if( current == NULL ) {
            if( !lrq_empty( &rq ) ) {
                current = lrq_pop( &rq );
                if( current->first_start < 0 ) current->first_start = (int)t;
                if( prev_tid != -1 && prev_tid != current->task_id )
                    M.cache_impacts++;
                M.ctx_voluntary++;
                in_ext = 0; ext_rem = 0;
                note = "dispatch";
            }
        } else if( head_prom || laxity_tie || def_fire ) {
            int ext = extension_time( current, &rq, (int)t );

            if( head_prom && ext < p->threshold ) {
                /* Preempt */
                LLFJob *preempted = current;
                preempted->preempt_count++;
                lrq_insert( &rq, preempted, (int)t );
                M.preemptions++;
                M.ctx_involuntary++;

                current = lrq_pop( &rq );
                if( current->first_start < 0 ) current->first_start = (int)t;
                if( prev_tid != -1 && prev_tid != current->task_id )
                    M.cache_impacts++;
                in_ext = 0; ext_rem = 0;
                note = "PREEMPT";
            } else {
                /* Defer switch (LLFRP extension) */
                int cap = current->remaining;
                ext_rem = ext < cap ? ext : cap;
                if( ext_rem < 1 ) ext_rem = 1;
                in_ext  = 1;
                note = "extend";
            }
        }

        /* (4) Execute one logical tick --------------------------------- */
        if( current ) {
            int is_new = ( current->remaining == current->wcet );
            int lax    = llfjob_laxity( current, (int)t );

            printf( "%4lld   T%d/J%-3d         %4d    %s\n",
                    t, current->task_id, current->job_id,
                    lax, note );
            fflush( stdout );

            /* Notify the sensor task to execute its quantum */
            xTaskNotify( p->sensor_handles[ current->task_id - 1 ],
                         is_new ? NOTIFY_NEW_JOB : NOTIFY_CONTINUE,
                         eSetValueWithOverwrite );

            /* Block until the sensor task signals quantum done */
            xSemaphoreTake( p->xTickDoneSem, portMAX_DELAY );

            current->remaining--;
            if( in_ext && ext_rem > 0 ) ext_rem--;
            prev_tid = current->task_id;
            M.busy_ticks++;

            if( current->remaining == 0 ) {
                current->completion = (int)t + 1;
                current->completed  = 1;
                if( current->completion > current->abs_deadline )
                    M.missed_deadlines++;
                llfjob_free( current );
                current = NULL;
                in_ext  = 0;
                ext_rem = 0;
            }
        } else {
            printf( "%4lld   IDLE\n", t );
            fflush( stdout );
            M.idle_ticks++;
            vTaskDelay( pdMS_TO_TICKS( TICK_WALL_MS ) );
        }
    }

    /* Cleanup any leftover jobs */
    if( current ) { llfjob_free( current ); current = NULL; }
    while( !lrq_empty( &rq ) ) { LLFJob *j = lrq_pop( &rq ); llfjob_free( j ); }

    metrics_print( &M, H, tasks, NUM_SENSOR_TASKS );

    printf( "\n[LLFRP] Simulation complete. Hyperperiod of %lld ticks done.\n", H );
    fflush( stdout );

    vTaskDelete( NULL );
}
