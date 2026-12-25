#ifndef __RASTERIZER_XBOX_TARGETS_H__
#define __RASTERIZER_XBOX_TARGETS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum e_rasterizer_target
{
	_rasterizer_target_render_primary = 0,
	_rasterizer_target_texture_accumulate,
	_rasterizer_target_dynamic_environment_map,
	_rasterizer_target_z,
	_rasterizer_target_display,
	_rasterizer_target_depth_of_field_primary,
	_rasterizer_target_depth_of_field_secondary,
	_rasterizer_target_bloom_primary,
	_rasterizer_target_bloom_secondary,
	_rasterizer_target_shadow_buffer,
	_rasterizer_target_shadow_primary,
	_rasterizer_target_shadow_secondary,
	_rasterizer_target_shadow_tertiary,
	_rasterizer_target_auxiliary1,
	_rasterizer_target_dynamic_gamma,
	_rasterizer_target_autoexposure_gamma_lut,
	_rasterizer_target_sun_glow_primary,
	_rasterizer_target_sun_glow_secondary,
	_rasterizer_target_render_secondary,
	_rasterizer_target_active_camo,
	_rasterizer_target_texture_camera,
	_rasterizer_target_water_reflection,
	_rasterizer_target_water_refraction,
	_rasterizer_target_particle_distortion,
	_rasterizer_target_z_texture,
	_rasterizer_target_convolution0,
	_rasterizer_target_convolution1,
	_rasterizer_target_convolution2,
	_rasterizer_target_motion_sensor = 29,
	_rasterizer_target_dynamic_environment_map_face0 = 33,
	_rasterizer_target_dynamic_environment_map_face1,
	_rasterizer_target_dynamic_environment_map_face2,
	_rasterizer_target_dynamic_environment_map_face3,
	_rasterizer_target_dynamic_environment_map_face4,
	_rasterizer_target_dynamic_environment_map_face5,

	k_rasterizer_target_count
};

/* ---------- forward declarations */

struct D3DSurface;
struct D3DTexture;

/* ---------- prototypes */

#endif // __RASTERIZER_XBOX_TARGETS_H__
