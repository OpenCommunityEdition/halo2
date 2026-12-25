/* ---------- headers */

#include "cseries/cseries.h"
#include "objects/objects.h"
#include "units/bipeds.h"

/* ---------- macros */

/* the assert on the flags of a dead biped has this text */
#undef TEST_FLAG

/* ---------- prototypes */

void biped_reset_pathfinding_location(long biped_index); // static, not matched yet
bool biped_verify_surface_reference(long surface_index, long object_index, long bsp_reference);

/* ---------- code */

void bipeds_dispose(void)
{
}

void bipeds_initialize_for_new_map(void)
{
}

void bipeds_dispose_from_old_map(void)
{
}

void biped_initialize_for_new_structure_bsp(long biped_index)
{
}

void biped_dispose_from_old_structure_bsp(long biped_index)
{
	biped_reset_pathfinding_location(biped_index);
}

bool biped_verify_surface_reference(long surface_index, long object_index, long bsp_reference) // static, but nothing calls it yet
{
	if (surface_index == NONE)
	{
		return false;
	}

	if (object_index == NONE)
	{
		return true;
	}

	return object_try_and_get(object_index) != NULL;
}
