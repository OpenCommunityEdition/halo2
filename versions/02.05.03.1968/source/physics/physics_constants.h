#ifndef __PHYSICS_CONSTANTS_H__
#define __PHYSICS_CONSTANTS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

union real_vector3d;

/* ---------- types */

struct s_physics_constants
{
	real gravity;
	real water_density;
	real air_density;
	real_vector3d velocity_frame;
	long character_ground_adhesion_forces_enable_time;
};

/* ---------- prototypes */

#ifdef DEBUG
real global_gravity_get(void);
real global_water_density_get(void);
real global_air_density_get(void);
#endif

/* ---------- globals */

extern s_physics_constants *g_physics_constants;

/* ---------- inline code */

#ifndef DEBUG
inline real global_gravity_get(void)
{
	return g_physics_constants->gravity;
}

inline real global_water_density_get(void)
{
	return g_physics_constants->water_density;
}

inline real global_air_density_get(void)
{
	return g_physics_constants->air_density;
}
#endif

#endif // __PHYSICS_CONSTANTS_H__
