/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "scenario/scenario.h"
#include "scenario/wind.h"
#include <stdio.h>

/* ---------- constants */

enum
{
	k_maximum_ensure_point_retries = 150
};

/* ---------- prototypes */

bool scenario_switch_structure_bsp_internal(short structure_bsp_index, bool unload_old_structure_bsp); // static, not matched yet

/* ---------- globals */

short global_structure_bsp_index = NONE;
scenario *global_scenario;
structure_lightmap *global_structure_lightmap;

/* ---------- code */

void scenario_dispose(void)
{
}

void scenario_dispose_from_old_map(void)
{
	wind_dispose_from_old_map();
}

void scenario_frame_update(real dt)
{
	wind_update();
}

#ifdef DEBUG

scenario *global_scenario_try_and_get(void)
{
	return global_scenario;
}

structure_lightmap *global_structure_lightmap_get(void)
{
	return global_structure_lightmap;
}

#endif

void scenario_location_from_point(location *location, real_point3d const *point);

void scenario_location_from_line(struct location *location, struct location const *start_location, real_point3d const *start_point, real_point3d const *end_point)
{
	scenario_location_from_point(location, end_point);
}

bool scenario_illumination_at_point(real_point3d const *point, real_vector3d *surface_normal, real_vector3d *radiosity_vector, real_rgb_color *radiosity_color, real_rgb_color *diffuse_color)
{
	bool success = false;

	if (true)
	{
		if (surface_normal)
		{
			*surface_normal = *global_up3d;
		}

		if (radiosity_vector)
		{
			*radiosity_vector = *global_left3d;
		}

		if (radiosity_color)
		{
			*radiosity_color = *global_real_rgb_white;
		}

		if (diffuse_color)
		{
			*diffuse_color = *global_real_rgb_white;
		}

		success = true;
	}

	return success;
}

bool scenario_ensure_point_within_world(real_point3d *point)
{
	short retries = 0;

	while (scenario_leaf_index_from_point(point) == NONE && retries++ < k_maximum_ensure_point_retries)
	{
		point->z += 0.05f;
	}

	return retries == 0;
}

long scenario_leaf_index_from_point(real_point3d const *point);

bool scenario_prepare_structure_bsp(short structure_bsp_index)
{
	return scenario_switch_structure_bsp_internal(structure_bsp_index, false);
}

bool scenario_switch_structure_bsp(short structure_bsp_index)
{
	return scenario_switch_structure_bsp_internal(structure_bsp_index, true);
}

short global_structure_bsp_index_get(void)
{
	return global_structure_bsp_index;
}
