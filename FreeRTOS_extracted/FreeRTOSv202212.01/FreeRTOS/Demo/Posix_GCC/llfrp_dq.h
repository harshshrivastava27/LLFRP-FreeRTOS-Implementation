/*
 * llfrp_dq.h  –  Deadline-ordered snapshot queue (used by extension_time)
 */

#ifndef LLFRP_DQ_H
#define LLFRP_DQ_H

#include "llfrp_job.h"

typedef struct {
    LLFJob **items;
    int      count;
    int      cap;
} LLFDeadlineQ;

void dq_init   ( LLFDeadlineQ *dq );
void dq_destroy( LLFDeadlineQ *dq );
void dq_insert ( LLFDeadlineQ *dq, LLFJob *j );

#endif /* LLFRP_DQ_H */
