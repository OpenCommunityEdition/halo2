#ifndef __SCENARIO_LIGHTS_H__
#define __SCENARIO_LIGHTS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- constants */

/* s_scenario_light_datum.flags */
enum
{
	_scenario_light_custom_geometry_bit = 0,
	NUMBER_OF_SCENARIO_LIGHT_FLAGS
};

enum
{
	_scenario_light_lightmap_type_default = 0,
	_scenario_light_lightmap_type_dynamic,
	_scenario_light_lightmap_type_mixed,
	_scenario_light_lightmap_type_static,
	k_number_of_scenario_light_lightmap_types
};

/* ---------- types */

struct s_scenario_light_datum
{
	short type;
	word flags;
	word lightmap_type;
	word lightmap_flags;
	real lightmap_half_life;
	real lightmap_light_scale;
	long unused0[29];
	real_point3d target_point;
	real width;
	real height_scale;
	real field_of_view;
	long unused1;
	real falloff_distance;
	real cutoff_distance;
	long unused2[32];
};

struct s_scenario_light
{
	short palette_index;
	short name_index;
	unsigned long placement_flags;
	real_point3d position;
	real_euler_angles3d rotation;
	real scale;
	long unused[4];
	s_scenario_light_datum light;
};

#endif // __SCENARIO_LIGHTS_H__
