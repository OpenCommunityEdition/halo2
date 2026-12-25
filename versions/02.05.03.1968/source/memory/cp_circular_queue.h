#ifndef __CP_CIRCULAR_QUEUE_H__
#define __CP_CIRCULAR_QUEUE_H__
#pragma once

/* ---------- types */

struct cp_circular_queue;

/* ---------- prototypes/CP_CIRCULAR_QUEUE.CPP */

cp_circular_queue *cp_circular_queue_new(char *, long, long);
void cp_circular_queue_delete(cp_circular_queue *);
bool cp_circular_queue_queue_data(cp_circular_queue *, void *, bool);
bool cp_circular_queue_dequeue_data(cp_circular_queue *, void *, bool);
void *cp_circular_queue_peek(cp_circular_queue *, bool);

#endif // __CP_CIRCULAR_QUEUE_H__
