/*
 * llfrp_rq.c  –  Ready queue (sorted singly-linked list by laxity)
 */

#include <stdlib.h>
#include "llfrp_rq.h"

void lrq_init( LLFReadyQ *rq ) { rq->head = NULL; rq->size = 0; }
int  lrq_empty( const LLFReadyQ *rq ) { return rq->head == NULL; }
LLFJob *lrq_peek( const LLFReadyQ *rq ) { return rq->head; }

static int higher_prio( const LLFJob *a, const LLFJob *b, int t )
{
    int la = llfjob_laxity( a, t );
    int lb = llfjob_laxity( b, t );
    if( la != lb )             return la < lb;
    if( a->task_id != b->task_id ) return a->task_id < b->task_id;
    return a->job_id < b->job_id;
}

void lrq_insert( LLFReadyQ *rq, LLFJob *j, int t )
{
    j->next = NULL;
    if( !rq->head || higher_prio( j, rq->head, t ) ) {
        j->next  = rq->head;
        rq->head = j;
        rq->size++;
        return;
    }
    LLFJob *cur = rq->head;
    while( cur->next && higher_prio( cur->next, j, t ) )
        cur = cur->next;
    j->next   = cur->next;
    cur->next = j;
    rq->size++;
}

/* Re-insert a preempted job (same as insert – laxity recomputed at t) */
void lrq_insert_back( LLFReadyQ *rq, LLFJob *j ) { /* caller passes t via lrq_insert */ }

LLFJob *lrq_pop( LLFReadyQ *rq )
{
    if( !rq->head ) return NULL;
    LLFJob *j = rq->head;
    rq->head  = j->next;
    j->next   = NULL;
    rq->size--;
    return j;
}

void lrq_destroy( LLFReadyQ *rq )
{
    LLFJob *cur = rq->head;
    while( cur ) {
        LLFJob *nx = cur->next;
        llfjob_free( cur );
        cur = nx;
    }
    rq->head = NULL;
    rq->size = 0;
}
