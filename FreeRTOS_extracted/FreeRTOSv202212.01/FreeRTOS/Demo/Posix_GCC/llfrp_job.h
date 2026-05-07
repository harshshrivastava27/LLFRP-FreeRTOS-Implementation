/*
 * llfrp_job.h  –  Job ADT (single instance of a periodic task)
 */

#ifndef LLFRP_JOB_H
#define LLFRP_JOB_H

typedef struct LLFJob {
    int job_id;
    int task_id;
    int instance;

    int release;
    int abs_deadline;
    int period;
    int wcet;
    int remaining;

    int first_start;    /* -1 until first dispatched    */
    int completion;     /* -1 until completed           */
    int preempt_count;
    int completed;

    struct LLFJob *next; /* intrusive list pointer        */
} LLFJob;

LLFJob *llfjob_create( int job_id, int task_id, int instance,
                        int release, int abs_deadline,
                        int period, int wcet );
void    llfjob_free( LLFJob *j );
int     llfjob_laxity( const LLFJob *j, int t );

#endif /* LLFRP_JOB_H */
