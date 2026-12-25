/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai_debug.h"
#include "math/real_math.h"

/* ---------- prototypes */

void ai_debug_lineofsight_reset(void);
short ai_debug_lineofsight_findpoint(real_point3d const *point, short cluster_index); // static, not matched yet
long ai_debug_lineofsight_storeray(short p0_index, short p1_index); // static, not matched yet

/* ---------- globals */

real global_ai_debug_drawstack_height;
real_point3d global_ai_debug_drawstack_last_position;
real_point3d global_ai_debug_drawstack_next_position;
ai_debug_state ai_debug;

/* ---------- code */

#ifdef DEBUG

void ai_debug_sound_point_set(void)
{
}

#endif

real_point3d *ai_debug_drawstack(void)
{
	global_ai_debug_drawstack_last_position = global_ai_debug_drawstack_next_position;
	point_from_line3d(&global_ai_debug_drawstack_last_position, global_up3d, global_ai_debug_drawstack_height, &global_ai_debug_drawstack_next_position);
	return &global_ai_debug_drawstack_last_position;
}

real_point3d *ai_debug_drawstack_offset(real height)
{
	global_ai_debug_drawstack_last_position = global_ai_debug_drawstack_next_position;
	global_ai_debug_drawstack_next_position.z += height;
	return &global_ai_debug_drawstack_last_position;
}

#ifdef DEBUG

void ai_debug_lineoffire_new(real_point3d *origin, real_vector3d *vector)
{
	ai_debug.lineoffire_valid = true;
	ai_debug.lineoffire_success = false;
	ai_debug.lineoffire_origin = *origin;
	ai_debug.lineoffire_vector = *vector;
	ai_debug.lineoffire_numpills = 0;
}

#endif
#ifdef DEBUG

void ai_debug_lineoffire_success(bool success)
{
	ai_debug.lineoffire_success = success;
}

#endif

void ai_debug_lineofsight_reset(void)
{
	ai_debug.lineofsight_numpoints = 0;
	ai_debug.lineofsight_numrays = 0;
}

#ifdef DEBUG

void ai_debug_lineofsight(real_point3d const *p0, short p0_cluster_index, real_point3d const *p1, short p1_cluster_index)
{
	ai_debug_lineofsight_storeray(
		ai_debug_lineofsight_findpoint(p0, p0_cluster_index),
		ai_debug_lineofsight_findpoint(p1, p1_cluster_index));
}

#endif
