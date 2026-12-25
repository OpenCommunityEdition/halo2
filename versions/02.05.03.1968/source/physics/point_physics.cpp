/* ---------- headers */

#include "cseries/cseries.h"
#include "physics/point_physics.h"

/* ---------- prototypes */

real point_physics_definition_get_mass(point_physics_definition *physics, real radius);

/* ---------- public code */

void point_physics_initialize(void)
{
}

void point_physics_dispose(void)
{
}

void point_physics_dispose_from_old_map(void)
{
}

real point_physics_definition_get_mass(
	point_physics_definition *physics,
	real radius)
{
	return physics->runtime_mass_over_radius_cubed * radius * radius * radius;
}
