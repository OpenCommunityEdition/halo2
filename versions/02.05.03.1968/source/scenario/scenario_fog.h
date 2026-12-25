#ifndef __SCENARIO_FOG_H__
#define __SCENARIO_FOG_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "game/materials.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum e_render_fog_mode
{
	_render_fog_mode_none = 0,
	_render_fog_mode_atmospheric,
	_render_fog_mode_sky_only,
	_render_fog_mode_planar,
	_render_fog_mode_planar_immersed,
	_render_fog_mode_planar_immersed_secondary,
	k_render_fog_mode_count
};

enum e_scenario_atmospheric_fog_camera_immersion_flags
{
	_scenario_atmospheric_fog_camera_immersion_disable_atmospheric_fog_bit = 0,
	_scenario_atmospheric_fog_camera_immersion_disable_secondary_fog_bit,
	_scenario_atmospheric_fog_camera_immersion_disable_planar_fog_bit,
	_scenario_atmospheric_fog_camera_immersion_invert_planar_fog_priorities_bit,
	_scenario_atmospheric_fog_camera_immersion_disable_water_bit,
	k_scenario_atmospheric_fog_camera_immersion_flag_count
};

/* ---------- types */

struct render_fog
{
	long mode;
	real_rgb_color clear_color;
	bool draw_sky;
	bool draw_sky_fog;
	real view_max_distance;
	bool view_max_distance_valid;

	real_rgb_color atmospheric_color;
	real atmospheric_max_density;
	real atmospheric_min_distance;
	real atmospheric_max_distance;

	real_rgb_color secondary_color;
	real secondary_max_density;
	real secondary_min_distance;
	real secondary_max_distance;

	real_rgb_color sky_fog_color;
	real sky_fog_max_density;
	/* blended with the planar fog */
	real_rgb_color sky_fog_color_adjusted;
	real sky_fog_alpha;

	long patchy_fog_definition_index;
	real_rgb_color patchy_color0;
	real_rgb_color patchy_color1;
	real patchy_min_density;
	real patchy_max_density;
	real patchy_min_distance;
	real patchy_max_distance;
	/* bit 1 of the patchy fog definition's flags */
	bool patchy_fog_sort_behind_transparents;

	long planar_fog_definition_index;
	real_rgb_color planar_color;
	real planar_max_density;
	real planar_max_distance;
	real planar_max_depth;
	real planar_min_atmospheric_depth;
	real planar_max_atmospheric_depth;
	/* the definition has no range of atmospheric depths */
	bool planar_atmospheric_depth_unlimited;
	real planar_eye_offset_scale;

	/* what the atmospheric fog changes about the planar fog */
	real_rgb_color planar_override_color;
	real planar_override_max_density;
	real planar_override_min_distance_bias;
	real planar_override_amount;

	real bloom_override_amount;
	real bloom_override_threshold;
	real bloom_override_brightness;
	real bloom_override_gamma_power;

	unsigned long camera_immersion_flags;

	real_plane3d fog_plane;
	bool fog_plane_valid;
	real planar_eye_distance_to_plane;
	real planar_eye_density;
	real planar_min_distance;
	bool planar_separate_mode;

	real atmospheric_planar_blend;
	real atmospheric_secondary_blend;
};

struct s_scenario_patchy_fog
{
	real_rgb_color colors[2];
	real minimum_density;
	real maximum_density;
	real minimum_distance;
	real maximum_distance;
	long unused[8];
	tag_reference patchy_fog;
};

struct s_scenario_atmospheric_fog_mixer
{
	long unused[1];
	string_id atmospheric_fog_source_name;
	string_id interpolator_name;
	short runtime_atmospheric_fog_source_index;
	short runtime_interpolator_index;
};

struct s_scenario_atmospheric_fog_palette_entry
{
	string_id name;

	real_rgb_color color;
	real spread_distance;
	long unused0[1];
	real maximum_density;
	real start_distance;
	real opaque_distance;

	real_rgb_color secondary_color;
	long unused1[1];
	real secondary_maximum_density;
	real secondary_start_distance;
	real secondary_opaque_distance;
	long unused2[1];

	real_rgb_color planar_color;
	real planar_maximum_density;
	real planar_override_amount;
	real planar_minimum_distance_bias;
	long unused3[11];

	s_scenario_patchy_fog patchy_fog;

	tag_block mixers;

	real bloom_override_amount;
	real bloom_override_threshold;
	real bloom_override_brightness;
	real bloom_override_gamma_power;

	word camera_immersion_flags;
	word pad;
};

struct s_scenario_planar_fog_palette_entry
{
	string_id name;
	tag_reference planar_fog;
	s_global_material_index runtime_global_material_type;
};

/* ---------- forward declarations */

struct location;

/* ---------- prototypes */

#endif // __SCENARIO_FOG_H__
