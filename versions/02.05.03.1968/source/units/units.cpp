/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "scenario/scenario.h"
#include "units/units.h"
#include <stddef.h>

/* ---------- macros */

#undef TEST_FLAG

/* ---------- types */

struct euler_axis_plan;
struct starting_weapon_info;

struct euler_axis_plan
{
	bool stopped;
	real initial_p;
	real initial_v;
	real accel_a;
	real accel_t;
	real coast_t;
	real decel_a;
	real decel_t;
};

/* ---------- prototypes */

bool unit_euler_axis_doplan(euler_axis_plan *plan, real delta_t, real current_location, real *out_location, real current_velocity, real *out_velocity);
long unit_get_weapon(unit_datum *unit, short inventory_index); // static, not matched yet

/* ---------- code */

bool unit_euler_axis_doplan(
	euler_axis_plan *plan,
	real delta_t,
	real current_location,
	real *out_location,
	real current_velocity,
	real *out_velocity)
{
	bool stopped = plan->stopped;
	real cur_location = current_location;
	real cur_velocity = current_velocity;

	if (!stopped)
	{
		real cur_t = delta_t;
		real t;

		if (cur_t > 0.0f && plan->accel_t > 0.0f)
		{
			t = MIN(cur_t, plan->accel_t);
			cur_location = cur_velocity * t + plan->accel_a * t * t / 2.0f + cur_location;
			cur_velocity = plan->accel_a * t + cur_velocity;
			cur_t -= t;
		}

		if (cur_t > 0.0f && plan->coast_t > 0.0f)
		{
			t = MIN(cur_t, plan->coast_t);
			cur_location = cur_velocity * t + cur_location;
			cur_t -= t;
		}

		if (cur_t > 0.0f && plan->decel_t > 0.0f)
		{
			t = MIN(cur_t, plan->decel_t);
			cur_location = cur_velocity * t + plan->decel_a * t * t / 2.0f + cur_location;
			cur_velocity = plan->decel_a * t + cur_velocity;
			cur_t -= t;
		}

		if (cur_t > 0.0f)
		{
			stopped = true;
		}
	}

	*out_location = cur_location;
	*out_velocity = cur_velocity;

	return stopped;
}

long unit_seat_get_occupant(long unit_index, short seat_index);

void unit_get_facing_vector(long unit_index, real_vector3d *facing_vector)
{
	object_get_orientation(unit_index, facing_vector, NULL);
}

bool unit_seat_filled(long parent_object_index, short seat_index)
{
	return unit_seat_get_occupant(parent_object_index, seat_index) != NONE;
}

long unit_inventory_get_weapon(long unit_index, short inventory_index)
{
	unit_datum *unit = unit_get(unit_index);

	return unit_get_weapon(unit, inventory_index);
}
