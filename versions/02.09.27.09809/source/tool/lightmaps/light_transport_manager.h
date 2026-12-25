#ifndef __LIGHT_TRANSPORT_MANAGER_H__
#define __LIGHT_TRANSPORT_MANAGER_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "tool/lightmaps/lightmap_memory.h"

/* ---------- types */

class c_lightmap_light;
class c_lightmap_proxy;
class c_photon_map;
class c_sh_rgb_coefficients;
class c_sample_location;

/* ---------- classes */

/* Lets the lights that belong together cast their photons, and tells how much light they give to a point. */
class c_light_transport_manager
{
public:
	c_light_transport_manager()
	{
		m_current_light = NULL;
	}

	void assign_photon_counts(long photon_count);
	void cast_photons(char const *description);
	void indirect_radiance_estimate(c_lightmap_proxy *proxy, real_point3d const *point, real_vector3d const *normal, real_rgb_color *radiance);
	void direct_radiance_at_point(c_lightmap_proxy *proxy, long triangle_index, real_point3d const *point, real_vector3d const *normal, real_vector3d const *geometric_normal, c_sample_location const *location, real_rgb_color *radiance, real_vector3d *incident_direction);
	void prt_radiance_along_vector(long a, long b, real_rgb_color *radiance);
	long clear();

private:
	bool cast_photon(real_point3d const *point, real_vector3d const *direction, real_rgb_color const *power, c_lightmap_light *light, long light_index);

public:
	c_lightmap_light *m_current_light;
	long m_photon_count;
	real m_power_per_photon;
	real m_total_power;
	real m_search_distance;
	long m_radiance_estimate_photon_count;
	long m_radiance_estimate_minimum_photon_count;
	c_lightmap_vector<c_lightmap_light *> m_lights;
	long m_index;
};

#endif // __LIGHT_TRANSPORT_MANAGER_H__
