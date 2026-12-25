/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "physics/physics_variables.h"

/* ---------- prototypes */

real physics_variable_position_get_seek_direction( real position, physics_variable_position const *definition, bool cyclical_position, real desired_position);

/* ---------- private code */

real physics_variable_position_get_seek_direction( // static, but nothing calls it yet
	real position,
	physics_variable_position const *definition,
	bool cyclical_position,
	real desired_position)
{
	real delta = desired_position - position;

	if (delta != 0.0f)
	{
		if (cyclical_position && fabs(delta) > (definition->maximum_position - definition->minimum_position) * 0.5f)
		{
			delta = -delta;
		}
		delta = delta > 0.0f ? 1.0f : -1.0f;
	}

	return delta;
}
