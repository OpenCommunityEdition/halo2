/* ---------- headers */

#include "cseries/cseries.h"
#include "effects/effects.h"
#include "effects/particle_system.h"
#include "memory/data.h"

/* ---------- globals */

s_data_array *effect_location_data;
s_data_array *effect_data;

/* ---------- code */

void effects_dispose(void)
{
	c_particle_system::dispose_from_game();

	if (effect_data)
	{
		effect_data = NULL;
	}

	if (effect_location_data)
	{
		effect_location_data = NULL;
	}
}

void effects_initialize_for_new_map(void)
{
	data_make_valid(effect_data);
	data_make_valid(effect_location_data);

	c_particle_system::initialize_for_map();
}

void effects_dispose_from_old_map(void)
{
	c_particle_system::dispose_from_map();

	data_make_invalid(effect_data);
	data_make_invalid(effect_location_data);
}

void effects_dispose_from_old_structure_bsp(void)
{
}
