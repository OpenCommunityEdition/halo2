/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/progress.h"
#include "cseries/track_memory.h"
#include "devices/device_definitions.h"
#include "errors/error_report.h"
#include "math/color_math.h"
#include "math/random_math.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "render/render_debug.h"
#include "tool/lightmaps/light_transport_manager.h"
#include "tool/lightmaps/lightmap_intermediate_geometry.h"
#include "tool/lightmaps/lightmap_light.h"
#include "tool/lightmaps/lightmap_proxy.h"
#include "tool/lightmaps/lightmaps.h"
#include "tool/lightmaps/lightmaps_util.h"
#include "tool/lightmaps/nu_grid.h"
#include "tool/lightmaps/photon_map.h"

#include <stdio.h>

/* ---------- constants */

#define THIS_FILE ".\\lightmaps\\light_transport_manager.cpp"

/* so that no photon is reflected for ever */
static real const k_maximum_photon_survival_probability = 0.95f;

#define k_photon_surface_offset 0.005f
#define k_minimum_light_luminance 0.0001f
#define k_minimum_photon_count_per_light 10

enum
{
	/* the photons of a light show what the light sees until their second reflection */
	k_maximum_visible_bounce_count = 1,

	k_maximum_lights_per_manager = 0x4000
};

/* _device_definition.lightmap_flags */
enum
{
	_device_not_in_lightmaps_bit = 0,
	_device_not_in_light_probes_bit
};

/* ---------- globals */

static long photon_report_index = NONE;

/* ---------- code */

c_light_transport_manager::c_light_transport_manager(long index)
{
	m_photon_map_index = index;
}

c_light_transport_manager::~c_light_transport_manager()
{
	long light_count = m_lights.size();

	for (long light_index = 0; light_index < light_count; light_index++)
	{
		match_delete(THIS_FILE, 51, m_lights[light_index]);
	}
	m_lights.clear();
}

void c_light_transport_manager::add_light(c_lightmap_light *light)
{
	m_lights.push_back(light);
}

/* Follows a photon until it is absorbed or leaves the level. */
bool c_light_transport_manager::cast_photon(real_point3d const *point, real_vector3d const *vector, real_rgb_radiance const *power, c_lightmap_light *light, long light_index)
{
	real_point3d position = *point;
	real_vector3d direction = *vector;
	bool absorbed = false;
	bool hit_anything = false;
	long bounce_count = 0;
	real_rgb_radiance radiance = *power;
	real distance = 0.0f;

	global_lightmap_statistics.photon_count += 1.0;

	while (!absorbed)
	{
		s_nu_grid_ray ray;
		s_nu_grid_hit hit;

		lightmap_ray_new(&position, &direction, true, true, &ray);
		global_lightmap_statistics.photon_raytest_count += 1.0;
		if (lightmap_test_ray(NULL, &ray, &hit))
		{
			hit_anything = true;
			if (!lightmap_hit_is_unlit(&hit))
			{
				bool reflected = false;
				bool transmitted = false;
				bool can_store_photon = false;
				bool store_photon = false;
				c_lightmap_material const *material;
				real_linear_rgb_color transmission;
				real_point3d next_position;
				real_vector3d next_direction;
				real_rgb_radiance next_radiance;
				real_rgb_radiance stored_radiance;
				real_point3d hit_position;

				switch (hit.type)
				{
				case _nu_grid_hit_type_opaque:
					if (!(dot_product3d(&hit.geometric_normal, &ray.direction) > 0.0f))
					{
						reflected = true;
						can_store_photon = true;
					}
					break;
				case _nu_grid_hit_type_alpha_tested:
					if (!(dot_product3d(&hit.geometric_normal, &ray.direction) > 0.0f))
					{
						material = lightmap_hit_get_material(&hit);
						if (material)
						{
							if (material->passes_alpha_test(&hit.texcoord))
							{
								reflected = true;
								can_store_photon = true;
							}
							else
							{
								transmitted = true;
								transmission.red = transmission.green = transmission.blue = 1.0f;
							}
						}
						else
						{
							match_vassert(THIS_FILE, 277, false, "bad alphatested material");
						}
					}
					break;
				case _nu_grid_hit_type_transparent:
					material = lightmap_hit_get_material(&hit);
					if (material)
					{
						material->get_transmission(&hit.texcoord, &transmission);
						transmitted = true;
					}
					else
					{
						match_vassert(THIS_FILE, 294, false, "bad transparent material");
					}
					break;
				case _nu_grid_hit_type_sky:
					match_unreachable(THIS_FILE, 300);
					break;
				}

				point_from_line3d(&hit.position, &hit.geometric_normal, k_photon_surface_offset, &hit_position);
				if (bounce_count <= k_maximum_visible_bounce_count)
				{
					light->add_visible_point(&hit_position);
				}

				distance += distance3d(&position, &hit_position);
				if (lightmap_roulette(light->get_attenuation(distance)))
				{
					if (reflected)
					{
						real_linear_rgb_color reflectance;

						lightmap_hit_get_reflectance(&hit, &reflectance, 0.5f);
						scale_reflectance(&reflectance, lightmap_hit_get_diffuse_scale(&hit));
						reflectance.red *= global_lightmap_control.global_diffuse_reflection;
						reflectance.green *= global_lightmap_control.global_diffuse_reflection;
						reflectance.blue *= global_lightmap_control.global_diffuse_reflection;
						next_radiance.red = radiance.red * reflectance.red;
						next_radiance.green = radiance.green * reflectance.green;
						next_radiance.blue = radiance.blue * reflectance.blue;
					}
					else if (transmitted)
					{
						next_radiance.red = radiance.red * transmission.red;
						next_radiance.green = radiance.green * transmission.green;
						next_radiance.blue = radiance.blue * transmission.blue;
					}
					else
					{
						next_radiance = radiance;
					}

					real survival_probability = normalize_radiance(&next_radiance);

					if (global_lightmap_control.store_direct_photons)
					{
						stored_radiance = radiance;
						if (m_current_light->m_casts_direct_light || bounce_count)
						{
							if (can_store_photon)
							{
								store_photon = true;
							}
						}
						else
						{
							store_photon = false;
						}
					}

					if (lightmap_roulette(MIN(survival_probability, k_maximum_photon_survival_probability)))
					{
						if (reflected)
						{
							real_vector3d reflected_direction;
							real_euler_angles2d reflected_angles;

							random_diffuse_vector(&hit.normal, &reflected_direction);
							normalize3d(&reflected_direction);
							euler_angles2d_from_vector3d(&reflected_angles, &reflected_direction);
							next_position = hit_position;
							next_direction = reflected_direction;
						}
						else if (transmitted)
						{
							lightmap_continue_ray(&position, &direction, &hit.position, &hit.geometric_normal, &next_position, &next_direction, true);
						}

						if (!global_lightmap_control.store_direct_photons && can_store_photon)
						{
							stored_radiance = next_radiance;
							store_photon = true;
						}
					}
					else
					{
						absorbed = true;
					}

					if (store_photon)
					{
						real_vector3d incident_direction;
						real_euler_angles2d incident_angles;
						real_euler_angles2d normal_angles;

						negate_vector3d(&direction, &incident_direction);
						normalize3d(&incident_direction);
						euler_angles2d_from_vector3d(&incident_angles, &incident_direction);
						euler_angles2d_from_vector3d(&normal_angles, &hit.normal);

						if (hit.element)
						{
							c_lightmap_proxy *proxy = hit.element->get_owner();

							if (proxy)
							{
								c_photon_map *photon_map = proxy->get_photon_map(m_photon_map_index);

								photon_map->add_photon(&hit_position, &incident_angles, &normal_angles, &stored_radiance, light_index);
							}
							else
							{
								printf("PHOTON CASTING no owner!\n");
							}
						}
						else
						{
							printf("PHOTON CASTING no element!\n");
						}

						if (photon_report_index != NONE)
						{
							real_argb_color color;

							render_debug_unique_color(light_index, &color);
							global_lightmap_control.error_report->add_line(photon_report_index, &position, &hit_position, &color);
						}
					}

					if (!absorbed && (reflected || transmitted))
					{
						position = next_position;
						direction = next_direction;
						radiance = next_radiance;
						if (reflected)
						{
							light_index = k_photon_no_light_index;
						}
					}

					if (hit.type == _nu_grid_hit_type_opaque)
					{
						bounce_count++;
					}
				}
				else
				{
					absorbed = true;
				}
			}
			else
			{
				absorbed = true;
			}
		}
		else
		{
			absorbed = true;
		}

	}

	return hit_anything;
}

void c_light_transport_manager::indirect_radiance_estimate(c_lightmap_proxy *proxy, real_point3d const *point, real_vector3d const *normal, real_rgb_radiance *radiance)
{
	if (proxy)
	{
		c_photon_map *photon_map = proxy->get_photon_map(m_photon_map_index);

		photon_map->radiance_estimate(m_search_distance, m_radiance_estimate_minimum_photon_count, m_radiance_estimate_photon_count, NONE, point, normal, radiance, m_power_per_photon);
	}
	else
	{
		printf("RADIANCE ESTIMATE: no owner!\n");
	}
}

/* Every light gets a share of the photons that is as large as its share of the power. */
void c_light_transport_manager::assign_photon_counts(long photon_count)
{
	long light_count = m_lights.size();
	long light_index;

	m_photon_count = photon_count;
	m_total_power = 0.0f;
	for (light_index = 0; light_index < light_count; light_index++)
	{
		c_lightmap_light const *light = m_lights[light_index];

		m_total_power += light->get_luminance() * light->m_power;
	}

	for (light_index = 0; light_index < light_count; light_index++)
	{
		c_lightmap_light *light = m_lights[light_index];
		real light_photon_count = (light->get_luminance() * light->m_power) / m_total_power * m_photon_count;

		light->m_photon_count = (long)MAX(light_photon_count, k_minimum_photon_count_per_light);
	}
	m_power_per_photon = m_total_power / m_photon_count;
}

void c_light_transport_manager::cast_photons(char const *description)
{
	long light_count = m_lights.size();
	long cast_photon_count = 0;

	for (long light_index = 0; light_index < light_count; light_index++)
	{
		c_lightmap_light *light = m_lights[light_index];

		if (light->get_luminance() > k_minimum_light_luminance && !light->m_checkerboard)
		{
			long light_photon_count = light->m_photon_count;
			long photon_count = (long)(light_photon_count / light->get_luminance());
			long photon_light_index = light->m_casts_direct_light ? light_index : k_photon_no_light_index;
			char progress_description[256];

			m_current_light = light;
			csnzprintf(progress_description, sizeof(progress_description), "casting photons %s (light %d of %d)", description, light_index + 1, light_count);
			lightmap_progress_new(progress_description);
			while (photon_count > 0)
			{
				real_point3d point;
				real_vector3d direction;
				real_rgb_radiance power;

				lightmap_progress_update(cast_photon_count, m_photon_count);
				if (light->get_random_cast_info(&point, &direction, &power))
				{
					cast_photon(&point, &direction, &power, light, photon_light_index);
					cast_photon_count++;
				}
				photon_count--;
			}
			lightmap_progress_done();
			m_current_light = NULL;
		}
	}
}

/* The light that comes to a point directly from the lights. The incident direction is that of the light that gives the most, and as long as it is bright. */
void c_light_transport_manager::direct_radiance_at_point(c_lightmap_proxy *proxy, long triangle_index, real_point3d const *point, real_vector3d const *normal, real_vector3d const *geometric_normal, s_nu_grid_ray_origin const *ray_origin, real_rgb_radiance *radiance, real_vector3d *incident_direction)
{
	long light_count = m_lights.size();
	real maximum_luminance = 0.0f;
	real_vector3d maximum_direction = *global_zero_vector3d;
	bool dislikes_photons = false;

	if (proxy && triangle_index != NONE)
	{
		c_lightmap_intermediate_geometry const *geometry = NULL;

		proxy->get_geometry(NULL, &geometry);
		dislikes_photons = geometry->triangle_dislikes_photons(triangle_index);
	}

	radiance->red = radiance->green = radiance->blue = 0.0f;

	if (global_lightmap_control.world_proxy->m_structure_proxy->m_sections.size() == 0)
	{
		for (long light_index = 0; light_index < light_count; light_index++)
		{
			c_lightmap_light *light = m_lights[light_index];

			if (light->m_casts_direct_light)
			{
				real_rgb_radiance light_radiance;
				real_xyz_radiance light_xyz_radiance;
				real_vector3d light_direction;

				light->direct_radiance_at_point(point, normal, geometric_normal, ray_origin, NONE, &light_radiance, &light_direction);
				rgb_radiance_to_xyz(&light_radiance, &light_xyz_radiance);
				if (light_xyz_radiance.y > maximum_luminance)
				{
					maximum_luminance = light_xyz_radiance.y;
					maximum_direction = light_direction;
				}
				radiance->red += light_radiance.red;
				radiance->green += light_radiance.green;
				radiance->blue += light_radiance.blue;
			}
		}
	}
	else
	{
		unsigned long light_bit_vector[BIT_VECTOR_SIZE_IN_LONGS(k_maximum_lights_per_manager)];
		long first_light_index = 0;
		long light_bit_vector_size = BIT_VECTOR_SIZE_IN_LONGS(light_count);

		/* only the lights whose photons are near the point */
		csmemset(light_bit_vector, 0, light_bit_vector_size * sizeof(unsigned long));
		if (proxy)
		{
			global_lightmap_control.world_proxy->find_lights_near_point(m_photon_map_index, m_search_distance, point, light_bit_vector);
		}
		if (dislikes_photons)
		{
			for (long light_index = 0; light_index < light_count; light_index++)
			{
				if (m_lights[light_index]->is_sun())
				{
					BIT_VECTOR_SET_FLAG(light_bit_vector, light_index, true);
				}
			}
		}

		for (long bit_vector_index = 0; bit_vector_index < light_bit_vector_size; bit_vector_index++)
		{
			if (light_bit_vector[bit_vector_index])
			{
				for (long bit_index = 0; bit_index < LONG_BITS; bit_index++)
				{
					long light_index = first_light_index + bit_index;

					if (BIT_VECTOR_TEST_FLAG(light_bit_vector, light_index))
					{
						c_lightmap_light *light = m_lights[light_index];

						if (light->m_casts_direct_light)
						{
							real_rgb_radiance light_radiance;
							real_xyz_radiance light_xyz_radiance;
							real_vector3d light_direction;

							light->direct_radiance_at_point(point, normal, geometric_normal, ray_origin, NONE, &light_radiance, &light_direction);
							rgb_radiance_to_xyz(&light_radiance, &light_xyz_radiance);
							if (light_xyz_radiance.y > maximum_luminance)
							{
								maximum_luminance = light_xyz_radiance.y;
								maximum_direction = light_direction;
							}
							radiance->red += light_radiance.red;
							radiance->green += light_radiance.green;
							radiance->blue += light_radiance.blue;
						}
					}
				}
			}
			first_light_index += LONG_BITS;
		}
	}

	scale_vector3d(&maximum_direction, maximum_luminance, incident_direction);
}

void c_light_transport_manager::prt_radiance_along_ray(s_nu_grid_ray const *ray, s_nu_grid_hit const *hit, real_rgb_radiance *radiance)
{
	long light_count = m_lights.size();

	radiance->red = radiance->green = radiance->blue = 0.0f;
	for (long light_index = 0; light_index < light_count; light_index++)
	{
		real_rgb_radiance light_radiance;

		m_lights[light_index]->prt_radiance_along_ray(ray, hit, &light_radiance);
		radiance->red += light_radiance.red;
		radiance->green += light_radiance.green;
		radiance->blue += light_radiance.blue;
	}
}

void delete_unwanted_device_objects()
{
	s_object_iterator iterator;
	object_datum const *device;

	object_iterator_begin(&iterator, _object_mask_device, 0);
	for (device = object_iterator_next(&iterator); device; device = object_iterator_next(&iterator))
	{
		word lightmap_flags = device_definition_get(device->definition_index)->device.lightmap_flags;

		if (TEST_FLAG(lightmap_flags, _device_not_in_lightmaps_bit) && !global_lightmap_control.light_probes_only
			|| TEST_FLAG(lightmap_flags, _device_not_in_light_probes_bit) && global_lightmap_control.light_probes_only)
		{
			printf("deleted unwanted device object\n");
			object_delete_immediately(iterator.index);
		}
	}
}
