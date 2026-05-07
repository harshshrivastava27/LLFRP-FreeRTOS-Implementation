/*
 * llfrp_dq.c  –  Deadline queue (ascending absolute deadline snapshot)
 */

#include <stdlib.h>
#include "llfrp_dq.h"

void dq_init( LLFDeadlineQ *dq )
{
    dq->items = NULL;
    dq->count = 0;
    dq->cap   = 0;
}

void dq_destroy( LLFDeadlineQ *dq )
{
    free( dq->items );
    dq->items = NULL;
    dq->count = dq->cap = 0;
}

static void dq_grow( LLFDeadlineQ *dq )
{
    int nc = dq->cap == 0 ? 8 : dq->cap * 2;
    LLFJob **n = realloc( dq->items, sizeof( LLFJob * ) * nc );
    if( !n ) return;
    dq->items = n;
    dq->cap   = nc;
}

void dq_insert( LLFDeadlineQ *dq, LLFJob *j )
{
    if( dq->count >= dq->cap ) dq_grow( dq );
    if( dq->count >= dq->cap ) return;

    int pos = dq->count;
    for( int i = 0; i < dq->count; i++ ) {
        LLFJob *x = dq->items[ i ];
        if( x->abs_deadline > j->abs_deadline ||
            ( x->abs_deadline == j->abs_deadline && x->task_id > j->task_id ) ) {
            pos = i;
            break;
        }
    }
    for( int i = dq->count; i > pos; i-- )
        dq->items[ i ] = dq->items[ i - 1 ];
    dq->items[ pos ] = j;
    dq->count++;
}
