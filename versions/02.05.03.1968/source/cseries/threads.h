#ifndef __THREADS_H__
#define __THREADS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum e_thread_priority
{
	_thread_priority_idle = 0,
	_thread_priority_lowest,
	_thread_priority_below_normal,
	_thread_priority_normal,
	_thread_priority_above_normal,
	_thread_priority_highest,
	_thread_priority_time_critical,
	k_thread_priority_count
};

/* ---------- types */

struct s_thread_handle
{
	void *handle;
};

struct s_mutex_handle
{
	void *handle;
};

struct s_event_handle
{
	void *handle;
};

struct s_semaphore_handle
{
	void *handle;
};

/* Takes a mutex and releases it at the end of the scope. */
class c_mutex_lock
{
public:
	c_mutex_lock(s_mutex_handle mutex);
	~c_mutex_lock();

private:
	s_mutex_handle m_mutex;
};

/* ---------- globals */

extern s_thread_handle const k_invalid_thread_handle;
extern s_mutex_handle const k_invalid_mutex_handle;
extern s_event_handle const k_invalid_event_handle;

/* ---------- prototypes */

void threads_initialize(void);
void threads_dispose(void);

#endif // __THREADS_H__
