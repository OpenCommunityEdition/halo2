#ifndef __OBJECT_DEFINITIONS_H__
#define __OBJECT_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "math/real_math.h"
#include "tag_files/tag_groups.h"
#include "math/function_definitions.h"
#include "math/color_math.h"

/* ---------- constants */

/* _object_definition.flags */
enum
{
	_object_does_not_cast_shadow_bit = 0,
	_object_transparency_self_occludes_bit,
	_object_artificially_bright_bit,
	_object_not_pathfinding_obstacle_bit,
	NUMBER_OF_OBJECT_DEFINITION_FLAGS
};

enum
{
	_object_function_invert_bit = 0,
	_object_function_mapping_does_not_control_activation_bit,
	_object_function_always_active_bit,
	_object_function_random_time_offset_bit
};

enum
{
	_object_runtime_scaled_change_colors_bit = 0,
	_object_runtime_user_specified_bounding_sphere_bit
};

enum
{
	_object_ai_properties_destroyable_cover_bit = 0,
	_object_ai_properties_pathfindable_on_destruction_bit,
	_object_ai_properties_dynamic_cover_bit
};

enum
{
	NUMBER_OF_CHANGE_COLOR_REFERENCES = 5
};

/* _object_definition.lightmap_shadow_mode */
enum
{
	_object_lightmap_shadow_mode_default = 0,
	_object_lightmap_shadow_mode_never,
	_object_lightmap_shadow_mode_always
};

/* ---------- macros */

#define object_definition_get(index) ((struct object_definition *)tag_get(OBJECT_DEFINITION_TAG, index))

/* ---------- types */

struct object_attachment_definition
{
	tag_reference type;
	c_old_string_id marker_name;
	short primary_scale_function_reference;
	short secondary_scale_function_reference;
	short change_color_reference;
	word pad;
	long unused[4];
};

struct object_ai_properties
{
	unsigned long flags;
	string_id type_name;
	long pad0;
	short ai_size;
	short leap_jump_speed;
};

struct _object_definition
{
	short type;
	word flags;
	real bounding_radius;
	real_point3d bounding_offset;
	real_point3d origin_offset;
	real acceleration_scale;
	unsigned long runtime_flags;
	long unused1[13];
	string_id default_model_variant;
	tag_reference model;
	long unused2[8];
	tag_reference modifier_shader;
	tag_reference creation_effect;
	long unused3[21];
	real render_bounding_radius;
	short function_modes[4];
	long unused4[11];
	short icon_text_index;
	short forced_shader_permutation_index;
	tag_block attachments;                        /* object_attachment_definition */
	tag_block widgets;                            /* object_definition_widget */
	tag_block functions;                          /* s_object_function_definition */
	tag_block change_colors;                      /* object_change_color_definition */
	tag_block predicted_resources;
};

/* Every kind of object starts like this. */
struct object_definition
{
	_object_definition object;
};

struct object_definition_widget
{
	tag_reference type;
	long unused[4];
};

struct s_object_function_definition
{
	unsigned long flags;
	string_id import_name;
	string_id export_name;
	string_id turn_off_with_function_name;
	real lower_bound;
	c_function_definition function;
	string_id scale_by;
};

struct object_change_color_initial_permutation
{
	real weight;
	real_rgb_color color_lower_bound;
	real_rgb_color color_upper_bound;
	string_id variant_name;
};

struct object_change_color_function
{
	long pad;
	unsigned long scale_flags;
	real_rgb_color color_lower_bound;
	real_rgb_color color_upper_bound;
	string_id darken_by;
	string_id scaled_by;
};

struct object_change_color_definition
{
	tag_block initial_permutations;               /* object_change_color_initial_permutation */
	tag_block functions;                          /* object_change_color_function */
};

#endif // __OBJECT_DEFINITIONS_H__
