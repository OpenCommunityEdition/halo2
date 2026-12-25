#ifndef __OBJECT_LIGHTS_H__
#define __OBJECT_LIGHTS_H__
#pragma once

/* ---------- headers */

#include "math/color_math.h"
#include "math/real_math.h"
#include "objects/objects.h"
#include "render/render.h"

/* ---------- constants */

enum
{
	_distant_lighting_raycast_sideways_bit = 0,
	_distant_lighting_block_on_textures_bit,
	_distant_lighting_artificially_bright_bit,
	NUMBER_OF_STATIC_LIGHTING_FLAGS
};

enum
{
	_distant_lighting_result_success = 0,
	_distant_lighting_result_temporary_failure,
	_distant_lighting_result_failure,
	_distant_lighting_result_hit_but_failure,
	k_distant_lighting_result_count
};

/* ---------- types */

struct render_radiosity;

/* Precomputed lighting of an object that asks for it, in the structure bsp. */
struct s_object_fake_lightprobe
{
	c_object_identifier object_identifier;
	render_lighting lighting;
};

/* ---------- forward declarations */

struct collision_result;
struct geometry_lightmap_lookup;
struct s_global_lighting_variables;

/* ---------- prototypes */

real object_get_self_illumination(long object_index);
void light_particle(real_point3d const *point, real_rgb_color *light_color, real_rgb_color *diffuse_color, bool block);
bool lights_prepare_for_object_static(long object_index, render_radiosity *lighting);
long lights_distant_lighting_at_point(long flags, real_point3d const *position, render_radiosity *lighting);
void build_distant_lights(long, render_radiosity *, render_lighting *);

/* ---------- globals */

extern render_lighting const default_object_lighting;

extern real object_light_ambient_base;
extern real object_light_distant_light_base;
extern real object_light_ambient_scale;
extern real object_light_secondary_scale;
extern real object_light_secondary_direction_lerp;
extern real object_light_accuracy_lower_bound;
extern real object_light_accuracy_upper_bound;
extern real object_light_accuracy_exponent;
extern bool object_light_interpolate;
extern real_rgb_color object_light_fake_sun_color;
extern bool object_light_new;
extern real object_light_ambient_brightness;
extern real object_light_primary_brightness;
extern real object_light_secondary_brightness;
extern real object_light_primary_exclusion_cone_lower_bound;
extern real object_light_primary_exclusion_cone_upper_bound;
extern real object_light_secondary_exclusion_cone_lower_bound;
extern real object_light_secondary_exclusion_cone_upper_bound;
extern real object_light_secondary_rotation;
extern bool debug_lightmap_sampling;
extern bool debug_object_lights;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct bitmap_data;
struct location;
union real_point3d;
union real_rgb_color;
union real_vector2d;
struct render_lighting;
struct structure_cluster;
struct structure_cluster_data;
struct structure_lightmap_section;
struct structure_lightmap_section_data;

void lights_illumination_at_point(real_point3d const *point, location const *location, real_rgb_color *color);
bool sample_lightmap(structure_cluster const *, structure_cluster_data const *, structure_lightmap_section const *, structure_lightmap_section_data const *, bitmap_data const *, long, real, real, real_rgb_color *, real *);
void shade_vector2d(real_vector2d const *v0, real_vector2d const *v1, real_vector2d const *v2, real s, real t, real_vector2d *result);
void lights_prepare_for_object_dynamic(long object_index, render_lighting *lighting);
void sample_diffuse_texture(structure_cluster const *, structure_cluster_data const *, bitmap_data const *, long, long, real, real, real_rgb_color *);

#endif // __OBJECT_LIGHTS_H__
