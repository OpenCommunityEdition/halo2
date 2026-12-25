/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/async.h"

/* ---------- constants */

enum
{
	k_default_async_buffer_size = 0x8000,
	k_dvd_sector_size = 0x800
};

/* ---------- types */

struct s_async_task_buffer_globals
{
	byte default_async_buffer[k_default_async_buffer_size];
	s_async_task *async_buffer_task;
	void *active_buffer;
	long active_buffer_size;
	bool non_default_buffer_in_use;
};

/* ---------- globals */

static s_async_task_buffer_globals g_async_task_buffer_state;

/* ---------- public code */

void async_task_buffer_initialize(void)
{
	g_async_task_buffer_state.async_buffer_task = NULL;
	g_async_task_buffer_state.active_buffer = g_async_task_buffer_state.default_async_buffer;
	g_async_task_buffer_state.active_buffer_size = sizeof(g_async_task_buffer_state.default_async_buffer);
}

void async_task_buffer_dispose(void)
{
}

long async_get_buffer_size(void)
{
	return g_async_task_buffer_state.active_buffer_size;
}

void async_release_buffer(void)
{
	g_async_task_buffer_state.non_default_buffer_in_use = false;
}
