/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/runtime_state.h"

/* ---------- types */

struct s_runtime_state_globals
{
	bool locked;
	void *base_address;
	long allocated_size;
	unsigned long size_checksum;
};

/* ---------- globals */

s_runtime_state_globals g_runtime_state_globals;

/* ---------- public code */

void runtime_state_initialize_for_new_map(void)
{
	g_runtime_state_globals.locked = true;
}

void runtime_state_dispose_from_old_map(void)
{
}
