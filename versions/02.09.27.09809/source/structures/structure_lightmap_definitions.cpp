/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/geometry_cache.h"
#include "geometry/geometry_definitions_new.h"
#include "math/real_math.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_lightmap_definitions.h"
#include "tag_files/tag_groups.h"

#ifdef TAG_BUILD
#include "math/spherical_harmonics.h"
#include "tag_files/tag_group_tags.h"

#include <math.h>
#endif

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\structures\\structure_lightmap_definitions.cpp"

/* ---------- globals */

bool lightmap_pointsample;

#ifdef TAG_BUILD

/* ---------- constants */

enum
{
	k_lighting_environment_sh_order = 3,
	k_lighting_environment_sh_coefficient_count = 9,
	k_sky_cube_map_resolution = 128
};

/* the sky models of the CIE */
enum
{
	_sky_model_cloudy = 0,
	_sky_model_partly_cloudy,
	_sky_model_clear
};

/* ---------- prototypes */

void geometry_block_info_initialize(geometry_block_info *block_info);
bool geometry_postprocess(long tag_index, geometry_section *geometry, geometry_section_info const *section_info);
bool geometry_section_build_block_info(long tag_index, tag_block *tag_section, geometry_block_info *block_info);
bool geometry_section_prepare_for_cache(long tag_index, void *owner_structure, long owner_structure_size, tag_block *tag_section, geometry_block_info *block_info, long cache_file_type, c_geometry_block_cache_interface *cache_interface);
bool geometry_section_verify_block_info(long tag_index, tag_block *tag_section, geometry_block_info *block_info);
long rasterizer_e3_hack_palette_new(void const *palette);
static void sky_model_evaluate(real_vector3d const *sun_direction, real_vector3d const *direction, real_vector3d const *color, real_vector3d *radiance, long sky_model, real intensity);

/* ---------- tag code */

static void sky_model_evaluate(real_vector3d const *sun_direction, real_vector3d const *direction, real_vector3d const *color, real_vector3d *radiance, long sky_model, real intensity)
{
	real_vector3d sun = *sun_direction;
	real luminance;

	normalize3d(&sun);

	if (sky_model == _sky_model_clear)
	{
		real cosine_gamma = dot_product3d(&sun, direction);

		luminance = (10.0f * expf(-3.0f * acosf(cosine_gamma)) + 0.45f * cosine_gamma * cosine_gamma + 0.91f)
			* (1.0f - expf(-1.0f / direction->k * 0.32f))
			/ ((10.0f * expf(-3.0f * acosf(sun.k)) + 0.45f * sun.k * sun.k + 0.91f) * 0.274f)
			* intensity;
	}
	else
	{
		luminance = (2.0f * direction->k + 1.0f) * intensity / 3.0f;
	}

	luminance = FLOOR(luminance, 0.0f);
	radiance->i = color->i * luminance;
	radiance->j = color->j * luminance;
	radiance->k = color->k * luminance;
}

/* The sky is sampled at every texel of a cube map, which counts with its solid angle. */
static void sky_model_to_spherical_harmonics(real_vector3d const *color, long sky_model, real_vector3d const *sun_direction, real intensity, real *red, real *green, real *blue)
{
	real red_sum[k_lighting_environment_sh_coefficient_count];
	real green_sum[k_lighting_environment_sh_coefficient_count];
	real blue_sum[k_lighting_environment_sh_coefficient_count];
	real weight_sum = 0.0f;
	real scale;
	long face_index;
	long coefficient_index;

	csmemset(red_sum, 0, sizeof(red_sum));
	csmemset(green_sum, 0, sizeof(green_sum));
	csmemset(blue_sum, 0, sizeof(blue_sum));

	for (face_index = 0; face_index < 6; face_index++)
	{
		long y;

		for (y = 0; y < k_sky_cube_map_resolution; y++)
		{
			real v = 2.0f * ((real)y / (k_sky_cube_map_resolution - 1)) - 1.0f;
			long x;

			for (x = 0; x < k_sky_cube_map_resolution; x++)
			{
				real u = 2.0f * ((real)x / (k_sky_cube_map_resolution - 1)) - 1.0f;
				real_vector3d direction;
				real_vector3d radiance;
				real basis[k_lighting_environment_sh_coefficient_count];
				real distance_squared;
				real weight;

				switch (face_index)
				{
				case 0:
					set_real_vector3d(&direction, v, u, 1.0f);
					break;
				case 1:
					set_real_vector3d(&direction, -1.0f, v, -u);
					break;
				case 2:
					set_real_vector3d(&direction, v, 1.0f, -u);
					break;
				case 3:
					set_real_vector3d(&direction, 1.0f, -v, -u);
					break;
				case 4:
					set_real_vector3d(&direction, v, -u, -1.0f);
					break;
				case 5:
					set_real_vector3d(&direction, v, -1.0f, u);
					break;
				}

				normalize3d(&direction);
				sky_model_evaluate(sun_direction, &direction, color, &radiance, sky_model, intensity);
				sh_eval_direction(basis, k_lighting_environment_sh_order, &direction);

				distance_squared = u * u + v * v + 1.0f;
				weight = 4.0f / (sqrtf(distance_squared) * distance_squared);
				weight_sum += weight;

				for (coefficient_index = 0; coefficient_index < k_lighting_environment_sh_coefficient_count; coefficient_index++)
				{
					red_sum[coefficient_index] += radiance.i * weight * basis[coefficient_index];
					green_sum[coefficient_index] += radiance.j * weight * basis[coefficient_index];
					blue_sum[coefficient_index] += radiance.k * weight * basis[coefficient_index];
				}
			}
		}
	}

	scale = 1.0f / weight_sum;

	for (coefficient_index = 0; coefficient_index < k_lighting_environment_sh_coefficient_count; coefficient_index++)
	{
		red[coefficient_index] = red_sum[coefficient_index] * scale * 10.0f;
		green[coefficient_index] = green_sum[coefficient_index] * scale * 10.0f;
		blue[coefficient_index] = blue_sum[coefficient_index] * scale * 10.0f;
	}
}

static void lighting_environment_build_procedural(long procedural_override, real_vector3d const *parameter0, real_vector3d const *parameter1, real parameter1_w, real *red, real *green, real *blue, real_vector3d *mean_incoming_light_direction, real_point3d *incoming_light_intensity)
{
	switch (procedural_override)
	{
	case _procedural_override_cie_clear_sky:
		sky_model_to_spherical_harmonics(parameter0, _sky_model_clear, parameter1, parameter1_w, red, green, blue);
		*mean_incoming_light_direction = *parameter1;
		incoming_light_intensity->x = parameter0->i;
		incoming_light_intensity->y = parameter0->j;
		incoming_light_intensity->z = parameter0->k;
		break;
	case _procedural_override_cie_partly_cloudy:
		sky_model_to_spherical_harmonics(parameter0, _sky_model_partly_cloudy, parameter1, parameter1_w, red, green, blue);
		*mean_incoming_light_direction = *parameter1;
		incoming_light_intensity->x = parameter0->i;
		incoming_light_intensity->y = parameter0->j;
		incoming_light_intensity->z = parameter0->k;
		break;
	case _procedural_override_cie_cloudy:
		sky_model_to_spherical_harmonics(parameter0, _sky_model_cloudy, parameter1, parameter1_w, red, green, blue);
		*mean_incoming_light_direction = *parameter1;
		incoming_light_intensity->x = parameter0->i;
		incoming_light_intensity->y = parameter0->j;
		incoming_light_intensity->z = parameter0->k;
		break;
	case _procedural_override_directional_light:
		sh_eval_directional_light(k_lighting_environment_sh_order, parameter1, parameter0->i, parameter0->j, parameter0->k, red, green, blue);
		*mean_incoming_light_direction = *parameter1;
		incoming_light_intensity->x = parameter0->i;
		incoming_light_intensity->y = parameter0->j;
		incoming_light_intensity->z = parameter0->k;
		break;
	case _procedural_override_cone_light:
		sh_eval_cone_light(k_lighting_environment_sh_order, parameter1, parameter1_w, parameter0->i, parameter0->j, parameter0->k, red, green, blue);
		*mean_incoming_light_direction = *parameter1;
		incoming_light_intensity->x = parameter0->i;
		incoming_light_intensity->y = parameter0->j;
		incoming_light_intensity->z = parameter0->k;
		break;
	case _procedural_override_sphere_light:
		sh_eval_spherical_light(k_lighting_environment_sh_order, parameter1, parameter1_w, parameter0->i, parameter0->j, parameter0->k, red, green, blue);
		*mean_incoming_light_direction = *global_up3d;
		incoming_light_intensity->x = parameter0->i;
		incoming_light_intensity->y = parameter0->j;
		incoming_light_intensity->z = parameter0->k;
		break;
	case _procedural_override_hemisphere_light:
		*mean_incoming_light_direction = *global_up3d;
		incoming_light_intensity->x = parameter0->i;
		incoming_light_intensity->y = parameter0->j;
		incoming_light_intensity->z = parameter0->k;
		sh_eval_hemisphere_light(k_lighting_environment_sh_order, global_up3d, *(real_rgb_color const *)parameter0, *(real_rgb_color const *)parameter1, red, green, blue);
		break;
	}
}

bool structure_lightmap_prepare_for_cache(long tag_index, c_geometry_block_cache_interface *cache_interface)
{
	bool success = true;
	structure_lightmap *lightmap = (structure_lightmap *)tag_get(STRUCTURE_LIGHTMAP_TAG, tag_index);

	if (lightmap->groups.count > 0)
	{
		structure_lightmap_group *group = TAG_BLOCK_GET_ELEMENT(&lightmap->groups, 0, structure_lightmap_group);
		long index;

		for (index = 0; index < group->clusters.count && success; index++)
		{
			lightmap_geometry_section *section = TAG_BLOCK_GET_ELEMENT(&group->clusters, index, lightmap_geometry_section);

			success &= geometry_section_prepare_for_cache(tag_index, section, sizeof(lightmap_geometry_section), &section->section_data, &section->block_info, 4, cache_interface);
		}

		for (index = 0; success && index < group->poop_definitions.count; index++)
		{
			lightmap_geometry_section *section = TAG_BLOCK_GET_ELEMENT(&group->poop_definitions, index, lightmap_geometry_section);

			success &= geometry_section_prepare_for_cache(tag_index, section, sizeof(lightmap_geometry_section), &section->section_data, &section->block_info, 4, cache_interface);
		}

		for (index = 0; index < group->geometry_buckets.count; index++)
		{
			structure_lightmap_geometry_bucket *bucket = TAG_BLOCK_GET_ELEMENT(&group->geometry_buckets, index, structure_lightmap_geometry_bucket);

			success &= geometry_section_prepare_for_cache(tag_index, bucket, sizeof(structure_lightmap_geometry_bucket), &bucket->bucket_data, &bucket->block_info, 4, cache_interface);
		}
	}

	return success;
}

bool structure_lightmap_postprocess(long tag_index, bool for_editing)
{
	if (!for_editing)
	{
		structure_lightmap *lightmap = (structure_lightmap *)tag_get(STRUCTURE_LIGHTMAP_TAG, tag_index);

		structure_lightmap_prepare_for_cache(tag_index, NULL);

		if (lightmap->groups.count > 0)
		{
			structure_lightmap_group *group = TAG_BLOCK_GET_ELEMENT(&lightmap->groups, 0, structure_lightmap_group);
			long palette_count = group->section_palettes.count;
			long palette_index;
			long environment_count;
			long environment_index;

			for (palette_index = 0; palette_index < palette_count; palette_index++)
			{
				long palette_handle = rasterizer_e3_hack_palette_new(tag_block_get_element(&group->section_palettes, palette_index));

				match_assert(THIS_FILE, 424, palette_handle==NONE || palette_handle==palette_index);
			}

			environment_count = group->lighting_environments.count;

			for (environment_index = 0; environment_index < environment_count; environment_index++)
			{
				structure_lightmap_lighting_environment *environment = TAG_BLOCK_GET_ELEMENT(&group->lighting_environments, environment_index, structure_lightmap_lighting_environment);
				real_rgb_color tint;

				if (environment->procedural_override != _procedural_override_none)
				{
					lighting_environment_build_procedural(environment->procedural_override, &environment->procedural_parameter0, &environment->procedural_parameter1, environment->procedural_parameter1_w,
						environment->red_coefficients, environment->green_coefficients, environment->blue_coefficients, &environment->mean_incoming_light_direction, &environment->incoming_light_intensity);
				}

				if (environment->color_tint.red == 0.0f && environment->color_tint.green == 0.0f && environment->color_tint.blue == 0.0f)
				{
					tint.red = 1.0f;
					tint.green = 1.0f;
					tint.blue = 1.0f;
				}
				else
				{
					tint = environment->color_tint;
				}

				sh_scale(environment->red_coefficients, k_lighting_environment_sh_order, environment->red_coefficients, tint.red * lightmap->prt_scale);
				sh_scale(environment->green_coefficients, k_lighting_environment_sh_order, environment->green_coefficients, tint.green * lightmap->prt_scale);
				sh_scale(environment->blue_coefficients, k_lighting_environment_sh_order, environment->blue_coefficients, tint.blue * lightmap->prt_scale);

				if (environment->bump_direction.i == 0.0f && environment->bump_direction.j == 0.0f && environment->bump_direction.k == 0.0f)
				{
					environment->bump_direction = environment->mean_incoming_light_direction;
				}
			}
		}
	}

	return true;
}

bool lightmap_geometry_section_postprocess(long tag_index, lightmap_geometry_section *section, bool for_editing)
{
	bool success = true;

	if (!for_editing)
	{
		if (!section->block_info.flags.test(_geometry_block_cached_bit))
		{
			if (section->section_data.count)
			{
				geometry_section *geometry = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, geometry_section);

				geometry_block_info_initialize(&section->block_info);
				success = geometry_postprocess(tag_index, geometry, &section->section_info);
				success = success && geometry_section_build_block_info(tag_index, &section->section_data, &section->block_info);
			}
		}
		else
		{
			success = success && geometry_section_verify_block_info(tag_index, &section->section_data, &section->block_info);
		}
	}

	return success;
}

bool structure_lightmap_build_geometry(long tag_index, c_geometry_block_cache_interface *cache_interface)
{
	bool success = true;
	structure_lightmap *lightmap = (structure_lightmap *)tag_get(STRUCTURE_LIGHTMAP_TAG, tag_index);

	if (lightmap->groups.count > 0)
	{
		structure_lightmap_group *group = TAG_BLOCK_GET_ELEMENT(&lightmap->groups, 0, structure_lightmap_group);
		long index;

		for (index = 0; index < group->clusters.count && success; index++)
		{
			success &= lightmap_geometry_section_postprocess(tag_index, TAG_BLOCK_GET_ELEMENT(&group->clusters, index, lightmap_geometry_section), false);
		}

		for (index = 0; success && index < group->poop_definitions.count; index++)
		{
			success &= lightmap_geometry_section_postprocess(tag_index, TAG_BLOCK_GET_ELEMENT(&group->poop_definitions, index, lightmap_geometry_section), false);
		}

		for (index = 0; index < group->geometry_buckets.count; index++)
		{
			success &= structure_lightmap_geometry_bucket_postprocess(tag_index, TAG_BLOCK_GET_ELEMENT(&group->geometry_buckets, index, structure_lightmap_geometry_bucket), false);
		}
	}

	return success & structure_lightmap_prepare_for_cache(tag_index, cache_interface);
}

#endif

/* ---------- public code */

bool structure_lightmap_section_data_available(structure_lightmap_section const *section)
{
	match_assert(THIS_FILE, 1179, section);

	return !geometry_cache_in_use() || geometry_cache_block_loaded(&section->block_info);
}

structure_lightmap_section_data const *structure_lightmap_section_get_cached_data(structure_lightmap_section const *section)
{
	structure_lightmap_section_data const *section_data = NULL;

	if (structure_lightmap_section_data_available(section))
	{
		section_data = TAG_BLOCK_GET_ELEMENT(&section->section_data, 0, structure_lightmap_section_data);
	}

	match_vassert(THIS_FILE, 1194, section_data, "structure_lightmap_section_data is unavailable (you must load it using geometry_cache_block_load!)");

	return section_data;
}

void structure_lightmap_test_expose(real, real, real)
{
}

bool runtime_lightmap_cluster_is_valid(structure_lightmap_group const *group, long cluster_index)
{
	bool valid = false;

	return valid;
}

bool lightmap_cluster_validate(structure_cluster const *cluster, structure_lightmap_section const *section, structure_lightmap_cluster_info const *cluster_info)
{
	bool result = false;
	structure_cluster_data const *cluster_data = TAG_BLOCK_GET_ELEMENT(&cluster->cluster_data, 0, structure_cluster_data);
	bool volume_matches = false;

	if (cluster_info)
	{
		real_rectangle3d intersection = *global_null_rectangle3d;

		if (real_rectangle3d_compute_intersection(&cluster->bounds, &cluster_info->bounds, &intersection))
		{
			real intersection_volume = real_rectangle3d_volume(&intersection);
			real cluster_volume = real_rectangle3d_volume(&cluster->bounds);
			real volume_threshold = 0.9f;

			if (MAX(cluster_volume, intersection_volume) > 0.0001f)
			{
				if (MIN(cluster_volume, intersection_volume) / MAX(cluster_volume, intersection_volume) > volume_threshold)
				{
					volume_matches = true;
				}
			}
			else
			{
				volume_matches = true;
			}
		}
	}

	if (cluster_info
		&& volume_matches
		&& cluster_data->section.parts.count == cluster_info->part_count
		&& cluster->section_info.total_vertex_count == cluster_info->total_vertex_count)
	{
		for (long part_index = 0; part_index < cluster_data->section.parts.count; part_index++)
		{
			geometry_part const *part = TAG_BLOCK_GET_ELEMENT(&cluster_data->section.parts, part_index, geometry_part);
			structure_lightmap_cluster_part const *cluster_part = TAG_BLOCK_GET_ELEMENT(&cluster_info->parts, part_index, structure_lightmap_cluster_part);

			if (cluster_part->strip_length == part->strip_length)
			{
				result = true;
			}
		}
	}

	return result;
}

void structure_lightmap_prepare_for_matching(long structure_bsp_index, long lightmap_index, structure_lightmap_group *group)
{
}

void structure_lightmap_finish_matching(long structure_bsp_index, long lightmap_index, structure_lightmap_group *group)
{
}

unsigned long generate_strip_crc(word *strip_indices, long strip_index_count)
{
	unsigned long crc = NONE;

	for (long strip_index = 0; strip_index < strip_index_count; strip_index++)
	{
		unsigned long value = strip_indices[strip_index] * (strip_index + 1);

		crc ^= value;
	}

	return crc;
}
