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

enum
{
	_render_fog_runtime_screen_use_sky_interpolator_bit = 0
};

/* render_fog.planar_mode */
enum
{
	_render_fog_planar_mode_none = 0,
	_render_fog_planar_mode_surface,
	_render_fog_planar_mode_immersed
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

enum
{
	_fog_definition_is_water_bit = 0,
	_fog_definition_atmosphere_dominant_bit,
	_fog_definition_screen_effect_only_bit,
	NUMBER_OF_FOG_DEFINITION_FLAGS
};

enum
{
	_render_planar_fog_mode_off = 0,
	_render_planar_fog_mode_on,
	_render_planar_fog_mode_fully_fogged
};

/* ---------- types */

struct fog_screen;

/* ---------- types */

struct render_fog
{
	word fog_definition_flags;
	word runtime_flags;
	real_rgb_color atmospheric_color;
	real atmospheric_maximum_density;
	real atmospheric_minimum_distance;
	real atmospheric_maximum_distance;
	long planar_mode;
	real_plane3d plane;
	real_rgb_color planar_color;
	real planar_maximum_density;
	real planar_maximum_distance;
	real planar_maximum_depth;
	real_vector3d planar_eye_offset;
	fog_screen const *screen;
	real screen_external_intensity;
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
