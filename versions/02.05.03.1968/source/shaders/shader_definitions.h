#ifndef __SHADER_DEFINITIONS_H__
#define __SHADER_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "math/function_definitions.h"
#include "math/real_math_types.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define SHADER_PASS_DEFINITION_TAG 'spas'
#define SHADER_TEMPLATE_DEFINITION_TAG 'stem'

enum e_shader_parameter_type
{
	_shader_parameter_type_bitmap = 0,
	_shader_parameter_type_value,
	_shader_parameter_type_color,
	_shader_parameter_type_switch,
	k_shader_parameter_type_count
};

enum e_shader_animation_type
{
	_shader_animation_type_bitmap_scale_uniform = 0,
	_shader_animation_type_bitmap_scale_x,
	_shader_animation_type_bitmap_scale_y,
	_shader_animation_type_bitmap_scale_z,
	_shader_animation_type_bitmap_translation_x,
	_shader_animation_type_bitmap_translation_y,
	_shader_animation_type_bitmap_translation_z,
	_shader_animation_type_bitmap_rotation_angle,
	_shader_animation_type_bitmap_rotation_axis_x,
	_shader_animation_type_bitmap_rotation_axis_y,
	_shader_animation_type_bitmap_rotation_axis_z,
	_shader_animation_type_value,
	_shader_animation_type_color,
	_shader_animation_type_bitmap_index,
	k_shader_animation_type_count
};

/* What a parameter writes to a constant. */
enum e_shader_component_mask
{
	_shader_component_mask_x_value = 0,
	_shader_component_mask_y_value,
	_shader_component_mask_z_value,
	_shader_component_mask_w_value,
	_shader_component_mask_xyz_rgb_color,
	_shader_component_mask_xy_2d_scale,
	_shader_component_mask_zw_2d_scale,
	_shader_component_mask_xyzw_2d_simple_transform,
	_shader_component_mask_xyw_row1_2d_affine_transform,
	_shader_component_mask_xyw_row2_2d_affine_transform,
	_shader_component_mask_xyzw_row1_3d_affine_transform,
	_shader_component_mask_xyzw_row2_3d_affine_transform,
	_shader_component_mask_xyzw_row3_3d_affine_transform,
	k_shader_component_mask_count
};

enum e_shader_texture_extern
{
	_shader_texture_extern_none = 0,
	_shader_texture_extern_vector_normalization,
	_shader_texture_extern_target_bump_accumulate,
	_shader_texture_extern_target_texture_accumulate,
	_shader_texture_extern_target_diffuse_accumulate,
	_shader_texture_extern_target_frame_buffer,
	_shader_texture_extern_target_z,
	_shader_texture_extern_unused7,
	_shader_texture_extern_target_shadow,
	_shader_texture_extern_light_falloff,
	_shader_texture_extern_light_gel,
	_shader_texture_extern_lightmap,
	_shader_texture_extern_light_falloff_or_gel,
	_shader_texture_extern_shadow_buffer,
	_shader_texture_extern_gradient_separate,
	_shader_texture_extern_gradient_product,
	_shader_texture_extern_hud_bitmap,
	_shader_texture_extern_active_camo,
	_shader_texture_extern_texture_camera,
	_shader_texture_extern_water_reflection,
	_shader_texture_extern_water_refraction,
	_shader_texture_extern_auxiliary1,
	_shader_texture_extern_auxiliary2,
	_shader_texture_extern_particle_distortion,
	_shader_texture_extern_convolution1,
	_shader_texture_extern_convolution2,
	_shader_texture_extern_active_camo_bump,
	_shader_texture_extern_first_person_scope,
	k_shader_texture_extern_count
};

/* s_shader_template_property.type */
enum e_shader_property_type
{
	_shader_property_type_diffuse_map = 1,
	_shader_property_type_lightmap_emissive_map,
	_shader_property_type_lightmap_emissive_color,
	_shader_property_type_lightmap_emissive_power,
	_shader_property_type_lightmap_resolution_scale
};

enum e_shader_framebuffer_blend_function
{
	_shader_framebuffer_blend_function_alpha_blend = 0,
	_shader_framebuffer_blend_function_multiply,
	_shader_framebuffer_blend_function_double_multiply,
	_shader_framebuffer_blend_function_add,
	_shader_framebuffer_blend_function_subtract,
	_shader_framebuffer_blend_function_component_min,
	_shader_framebuffer_blend_function_component_max,
	_shader_framebuffer_blend_function_alpha_multiply_add,
	NUMBER_OF_SHADER_FRAMEBUFFER_BLEND_FUNCTIONS
};

/* A value that the game supplies, see rasterizer_shader_get_value_override. */
enum
{
	_shader_value_extern_object_function = 6
};

/* s_shader_pass_constant.type, of a vertex shader */
enum
{
	_shader_constant_type_vn = 0,
	_shader_constant_type_cn
};

/* s_shader_postprocess_texture.flags */
enum
{
	_shader_postprocess_texture_no_mipmap_lod_bit = 0
};

/* ---------- types */

struct s_shader_runtime_constant
{
	long register_index;
	long type;
	real values[4];
};

struct s_shader_animation_property
{
	word type;
	string_id input_name;
	string_id range_name;
	real time_period;
	c_function_definition function;
};

struct s_shader_parameter
{
	string_id name;
	word type;
	tag_reference bitmap;
	real value;
	real_rgb_color color;
	tag_block animation_properties;
};

struct s_shader_definition
{
	tag_reference shader_template;
	string_id material_name;
	tag_block runtime_properties;
	byte unknown14[2];
	word flags;
	tag_block parameters;

	/* s_shader_postprocess_global_lighting_model */
	tag_block postprocess_definition;

	long runtime_profile_taco;

	/* long, by global lighting model */
	tag_block lighting_model_indices;

	tag_reference light_response;
	word level_of_detail_bias;
	word specular_type;
	word lightmap_type;
	word pad42;
	real lightmap_specular_brightness;
	real lightmap_ambient_bias;
	tag_block postprocess_properties;
	real added_depth_bias_offset;
	real added_depth_bias_slope_scale;
};

/* What a shader draws with one of the global lighting models. */
struct s_shader_postprocess_global_lighting_model
{
	word lighting_model;
	word pad;
	long unknown04[2]; /* 0x04 */

	/* s_shader_postprocess_layer */
	tag_block layers;
};

struct s_shader_postprocess_layer
{
	/* s_shader_postprocess_pass */
	tag_block passes;
};

struct s_shader_postprocess_pass
{
	tag_reference shader_pass;

	/* s_shader_postprocess_implementation */
	tag_block implementations;
};

/* A constant, and the parameters of the shader that change it. */
struct s_shader_postprocess_vertex_shader_constant
{
	byte unknown0[2];
	byte constant_index;
	byte unknown3;
	real_vector4d value;

	/* s_shader_postprocess_overlay */
	tag_block overlays;
};

struct s_shader_postprocess_pixel_shader_constant
{
	/* the combiner stage, 8 is the final combiner */
	byte stage_index;
	char register_index;
	byte unknown2[2];
	pixel32 value;

	/* s_shader_postprocess_overlay */
	tag_block overlays;
};

struct s_shader_postprocess_texture
{
	tag_reference bitmap;
	word bitmap_index;
	word texture_extern;
	word flags;
	byte unknown16[14];
};

struct s_shader_postprocess_override_state
{
	byte unknown0[2];
	byte state_index;
	byte unknown3;
};

/* An animated parameter if there is no extern. */
struct s_shader_postprocess_overlay
{
	char parameter_index;
	byte extern_index;
	byte component_mask;
	byte pad;
};

struct s_shader_postprocess_implementation
{
	tag_block vertex_shader_constants;            /* s_shader_postprocess_vertex_shader_constant */
	tag_block pixel_shader_constants;             /* s_shader_postprocess_pixel_shader_constant */
	tag_block textures;                           /* s_shader_postprocess_texture */
	tag_block override_states;                    /* s_shader_postprocess_override_state */
};

struct s_shader_template_property
{
	word type;
	string_id parameter_name;
};

struct s_shader_template_parameter
{
	string_id name;
	tag_data explanation;
	word type;
	word flags;
	tag_reference default_bitmap;
	real default_value;
	real_rgb_color default_color;
	byte unknown3c[8];
};

struct s_shader_template_category
{
	string_id name;
	tag_block parameters;
};

struct s_shader_template
{
	tag_data documentation;
	string_id default_material_name;
	byte unknown18[6];
	word flags;
	tag_block properties;
	tag_block categories;
	tag_reference light_response;
	byte unknown28[24];
	tag_reference auxiliary1_shader;
	short auxiliary1_layer;
	byte unknown4a[2];
	tag_reference auxiliary2_shader;
	short auxiliary2_layer;
	byte unknown56[2];
	tag_block postprocess_definition;
};

struct s_shader_pass_parameter
{
	string_id name;
	tag_data explanation;
	word type;
	word flags;
	tag_reference default_bitmap;
	real default_value;
	real_rgb_color default_color;
};

struct s_shader_pass
{
	tag_data documentation;
	tag_block parameters;
	byte unknown20[4];
	tag_block implementations;                    /* s_shader_pass_implementation */
	tag_block postprocess_implementations;        /* s_shader_pass_postprocess_implementation */
};

/* Where a parameter of the shader, or a value of the game, goes. */
struct s_shader_pass_constant
{
	string_id parameter_name;
	word source_extern;
	word type;
	short register_index;
	word component_mask;
};

struct s_shader_pass_implementation
{
	byte unknown0[32];
	tag_block vertex_shader_constants;            /* s_shader_pass_constant */
	byte unknown2c[24];
	tag_block pixel_shader_constants;             /* s_shader_pass_constant */
	byte unknown50[344];
};

struct s_shader_pass_vs_Vn_constant
{
	char register_index;
	byte constant_index;
};

struct s_shader_pass_vs_Cn_constant
{
	char register_index;
	byte constant_index;
	byte count;
	byte pad;
};

struct s_shader_pass_state
{
	word state;
	short texture_stage;
	unsigned long value;
};

struct s_shader_pass_postprocess_implementation
{
	byte unknown0[16];
	word pixel_shader_type;
	word unknown12;
	unsigned long pixel_shader[60]; /* a D3DPIXELSHADERDEF */
	tag_block vs_Vn_constants;                    /* s_shader_pass_vs_Vn_constant */
	tag_block vs_Cn_constants;                    /* s_shader_pass_vs_Cn_constant */
	tag_block vs_constants;                       /* real_vector4d */
	byte unknown128[4];
	word texture_count;
	word unknown12e;
	tag_block states;                             /* s_shader_pass_state */
};

#pragma pack(push, 2)

#pragma pack(pop)

#pragma pack(push, 1)

#pragma pack(pop)

#pragma pack(push, 2)

#pragma pack(pop)

#endif // __SHADER_DEFINITIONS_H__
