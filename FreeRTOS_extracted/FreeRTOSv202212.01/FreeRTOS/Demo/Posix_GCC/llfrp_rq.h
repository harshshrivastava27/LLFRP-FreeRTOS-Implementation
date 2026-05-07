/*
 * llfrp_rq.h  –  Ready queue sorted by laxity (LLF priority)
 */

#ifndef LLFRP_RQ_H
#define LLFRP_RQ_H

#include "llfrp_job.h"

typedef struct {
    LLFJob *head;
    int     size;
} LLFReadyQ;

void    lrq_init   ( LLFReadyQ *rq );
void    lrq_insert ( LLFReadyQ *rq, LLFJob *j, int t );
LLFJob *lrq_pop    ( LLFReadyQ *rq );
LLFJob *lrq_peek   ( const LLFReadyQ *rq );
int     lrq_empty  ( const LLFReadyQ *rq );
void    lrq_insert_back( LLFReadyQ *rq, LLFJob *j ); /* re-insert preempted */
void    lrq_destroy( LLFReadyQ *rq );

#endif /* LLFRP_RQ_H */
