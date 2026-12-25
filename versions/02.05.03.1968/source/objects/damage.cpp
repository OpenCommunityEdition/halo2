/* ---------- headers */

#include "cseries/cseries.h"
#include "objects/damage.h"

/* ---------- globals */

bool debug_damage_this_event = false;
static long global_debug_damage_object_index;

/* ---------- code */

void damage_initialize(void)
{
}

void damage_dispose(void)
{
}

void damage_initialize_for_new_map(void)
{
	debug_damage_this_event = false;
	global_debug_damage_object_index = NONE;
}

void damage_dispose_from_old_map(void)
{
}

void damage_render_debug(void)
{
}
