#ifndef __ASYNC_H__
#define __ASYNC_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/threads.h"
#include "memory/static_arrays.h"

/* ---------- constants */

#define INVALID_ASYNC_TASK_ID NONE

enum async_completion
{
	_async_completion_retry = 0,
	_async_completion_done
};

enum async_category
{
	_async_category_none = 0,
	_async_category_background_copy,
	_async_category_cache_misc,
	_async_category_cache_file_texture,
	_async_category_cache_file_geometry,
	_async_category_cache_file_sound,
	_async_category_cache_file_animation,
	_async_category_text,
	_async_category_saved_games,
	k_async_category_count
};

enum async_priority
{
	_async_priority_background_loading = 0,
	_async_priority_predicted,
	_async_priority_important_non_blocking,
	_async_priority_sound,
	_async_priority_very_important_non_blocking,
	_async_priority_blocking_generic,
	_async_priority_blocking_render,
	_async_priority_blocking_animation,
	k_async_priorities_count
};

enum e_yield_reason
{
	_yield_for_unknown = 0,
	_yield_for_sound_cache,
	_yield_for_texture_cache,
	_yield_for_geometry_cache,
	_yield_for_font_cache,

	/* The profile section of this one has the name of the font cache as well. */
	_yield_for_animation_cache
};

/* ---------- types */

/* Every kind of task has its own struct of at most this size. */
struct async_task
{
	long data[10];
};

/* An assert spells it like this. */

struct async_statistics
{
	long free_list_locks;
	long work_list_locks;
	long work_callbacks;
	long work_retired;
	long milliseconds_yielded;
	long empty_queue_sleeps;
	long free_list_get_stalls;
	long last_semaphore_count;
	long seeks;
	long read_bytes;
	long write_bytes;
	long reads;
	long writes;
};

struct s_async_priority_level_statistics
{
	long minimum_completion_ms;
	long maximum_completion_ms;
	long average_completion_ms;
};

struct async_priority_statistics
{
	s_async_priority_level_statistics priority_level_stats[k_async_priorities_count];
};

inline ENUM_POSTFIX_INCREMENT(async_category)

/* ---------- forward declarations */

struct _EXCEPTION_POINTERS;

/* ---------- prototypes */

void async_initialize(void);
void async_dispose(void);
void async_idle(void);
bool async_category_in_queue(async_category category);
long async_task_add(async_priority priority, async_task *task, async_category category, async_completion (*callback)(async_task *), bool volatile *done);
long async_tasks_in_queue(void);
async_priority get_current_thread_priority(void);
bool async_task_change_priority(long id, async_priority new_priority);
void async_yield_until_done_function(void *data, bool (*callback)(void *), bool idle_sound, e_yield_reason yield_reason);
bool simple_yield_function(void *flag);
void async_yield_until_done_attributed(bool volatile *done, bool idle_sound, e_yield_reason yield_reason);
void async_yield_until_done(bool volatile *done, bool idle_sound);
void async_statistics_display(void);
void volatile_memcpy(void *void_dst, void volatile *void_src, long count);
void async_statistics_get(async_statistics *out_statistics);
void async_priority_statistics_get(async_priority_statistics *out_statistics);
void async_task_buffer_initialize(void);
void async_task_buffer_dispose(void);
long async_get_buffer_size(void);
void *async_get_buffer(async_task *task_buffer_is_for, bool *virgin_buffer);
void async_release_buffer(void);
void async_set_buffer(void *new_buffer, long new_buffer_size);
void async_reset_buffer(void);

inline bool async_test_completion_flag(void *flag);

/* ---------- globals */

extern bool g_async_display_statistics;
extern bool g_async_record_statistics;
extern bool g_async_display_timings;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct async_task;

bool async_defer_work(async_completion (*)(async_task *), async_task *, bool volatile *);

/* ---------- inline code */

inline bool async_test_completion_flag(void *flag)
{
	return *(bool volatile *)flag;
}

#endif // __ASYNC_H__
