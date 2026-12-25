/* ---------- headers */

#include "cseries/cseries.h"
#include "physics/point_physics.h"

/* ---------- types */

struct point_physics_definition
{
	unsigned long flags;
	real runtime_mass_over_radius_cubed;
	real runtime_water_buoyancy_scale;
	real runtime_air_buoyancy_scale;
	long unused1[4];
	real density;
	real air_friction;
	real water_friction;
	real contact_friction;
	real elasticity;
	long unused2[3];
};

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
