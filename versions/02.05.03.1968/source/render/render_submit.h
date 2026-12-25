#ifndef __RENDER_SUBMIT_H__
#define __RENDER_SUBMIT_H__
#pragma once

/* ---------- headers */

#include "render/render.h"
#include "render/render_primitive.h"
#include "shaders/shader_postprocess_definitions.h"
#include "visibility/visibility_collection.h"

/* ---------- constants */

/* Named after the strings in render_scene_type_names and geometry_type_names. */
enum
{
	_render_submit_profile_type_visible = 0,
	_render_submit_profile_type_lit,
	_render_submit_profile_type_shadowing,
	k_renders_submit_profile_type_count
};

enum
{
	_render_submit_geometry_type_models = 0,
	_render_submit_geometry_type_environment,
	_render_submit_geometry_type_instances,
	_render_submit_geometry_type_transparent,
	_render_submit_geometry_type_particles,
	_render_submit_geometry_type_sky,
	k_render_submit_geometry_type_count
};

enum
{
	_render_submit_attribute_count = 0,
	_render_submit_attribute_primitives,
	_render_submit_attribute_calls,
	_render_submit_attribute_indices,
	k_render_submit_attribute_count
};

/* ---------- forward declarations */

enum e_collection_type;
struct render_part_info;
union real_point3d;
union real_rgb_color;
union real_vector3d;
struct real_plane3d;
struct s_rendered_geometry;
struct s_shader_pass_postprocess_implementation_new;

/* ---------- prototypes */

void render_submit_profile_reset(void);
unsigned long render_submit_profile_get(long list_index, long geom_type, long attribute);
void render_submit_profile_render(void);
void render_submit_profile_increment(long list_index, long geom_type, long attribute);
void render_submit_profile_add(long list_index, long geom_type, long attribute, long amount);
void render_submit_dynamic_geometry(long, long, long, void (*)(long, long, long, long, long, long), long);

/* ---------- globals */

extern bool render_submit_opaque;
extern bool render_submit_transparent;
extern bool render_decorators;
extern bool render_debug_decorator_visibility;
extern bool render_debug_decorator_octree;
extern bool render_debug_decorator_group_visibility;
extern bool render_debug_decorators;
extern bool render_debug_single_shader;
extern bool render_debug_simple_shader;
extern bool render_submit_profile_enabled;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void render_submit_scene(long);

/* ---------- inline code */

inline short get_render_primitive_list_index(long collection_type, bool lit, bool shadow_casting)
{
	short render_primitive_list_index = NONE;

	if (collection_type == _visibility_collection_type_camera)
	{
		render_primitive_list_index = _render_primitive_list_type_visible;
	}
	else if (lit)
	{
		render_primitive_list_index = _render_primitive_list_type_lit;
	}
	else if (shadow_casting)
	{
		render_primitive_list_index = _render_primitive_list_type_shadow_casting;
	}

	return render_primitive_list_index;
}

inline real render_submit_calculate_lod_screen_pixels(byte screen_pixels_div_4, real lod_mipmap_magic_number)
{
	return (real)screen_pixels_div_4 * 4.0f * lod_mipmap_magic_number * g_shader_and_mipmap_lod_scale;
}

#endif // __RENDER_SUBMIT_H__
