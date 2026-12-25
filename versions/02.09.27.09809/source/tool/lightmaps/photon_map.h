#ifndef __PHOTON_MAP_H__
#define __PHOTON_MAP_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "math/real_math.h"

/* ---------- constants */

enum
{
	/* a photon has 14 bits for the light it came from; this one means that it was reflected on its way */
	k_photon_no_light_index = 0x3FFF
};

/* ---------- prototypes */

void photon_map_initialize_tables();
void photon_map_store_photon(real_point3d const *position, real_euler_angles2d const *incident_angles, real_euler_angles2d const *normal_angles, real_rgb_radiance const *power, long light_index);
void photon_map_radiance_estimate(real search_distance, long minimum_photon_count, long maximum_photon_count, long light_index, real_point3d const *point, real_vector3d const *normal, real_rgb_radiance *radiance, real power_per_photon);

#endif // __PHOTON_MAP_H__
