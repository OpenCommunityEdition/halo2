#ifndef __THREADS_WINDOWS_H__
#define __THREADS_WINDOWS_H__
#pragma once

/* ---------- types */

struct mutex;
struct thread;

/* ---------- prototypes/THREADS_WINDOWS.CPP */

thread *create_thread(long (*)(void *), void *, unsigned long);
unsigned char thread_has_exited(thread *, long *);
void dispose_thread(thread *thread_reference);
mutex *create_mutex(void);
unsigned char take_mutex(mutex *mutex_reference, unsigned char milliseconds_to_wait);
void release_mutex(mutex *mutex_reference);
void dispose_mutex(mutex *mutex_reference);
void begin_critical_section(void);
void end_critical_section(void);
void process_pause(unsigned long);

#endif // __THREADS_WINDOWS_H__
