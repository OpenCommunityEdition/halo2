#ifndef __RENDER_LIGHTS_H__
#define __RENDER_LIGHTS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

/* The flags of the light that is being rendered. */
enum
{
	_global_render_light_is_spherical_bit = 0,
	_global_render_light_has_specular_bit,
	_global_render_light_casts_shadows_bit,
	_global_render_light_shadow_3_tap_bit,
	_global_render_light_is_lightmap_bit,
	_global_render_light_is_self_shadowing_bit,
	_global_render_light_is_cinematic_shadow_bit
};

/* The implementations of the shader passes that draw the light. */
enum
{
	_shadow_buffer_generate_implementation_skinned_lightmap = 0,
	_shadow_buffer_generate_implementation_skinned,
	_shadow_buffer_generate_implementation_rigid
};

enum
{
	_shadow_buffer_apply_implementation_1_tap = 0,
	_shadow_buffer_apply_implementation_3_tap,
	_shadow_buffer_apply_implementation_no_shadow,
	_shadow_buffer_apply_implementation_lightmap_self_shadow,
	_shadow_buffer_apply_implementation_lightmap,
	_shadow_buffer_apply_implementation_cinematic = 6
};

enum
{
	_lightaccum_implementation_specular = 0,
	_lightaccum_implementation_spherical,
	_lightaccum_implementation_shadowed,
	_lightaccum_implementation_diffuse,
	_lightaccum_implementation_first_person
};

enum
{
	_lightaccum_specular_implementation_spherical = 0
};

/* ---------- forward declarations */

enum string_id;
class c_visibility_collection;
struct light_geometry;
struct light_state;

/* ---------- prototypes */

/* ---------- globals */

extern bool debug_lights;
extern bool debug_light_passes;
extern bool render_default_lighting;
extern bool render_lights_specular_fade_disable;
extern bool k_render_debug_lightmap_shadows;
extern bool k_render_shadow_force_self_shadow;
extern bool render_default_lighting_at_console;
extern bool render_default_lighting_automatic;
extern long render_light_restrict_by_light_index;
extern bool render_light_traversal;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void render_lights(void);

#endif // __RENDER_LIGHTS_H__
