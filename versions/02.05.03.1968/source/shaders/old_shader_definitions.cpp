/* ---------- headers */

#include "cseries/cseries.h"
#include "shaders/old_shader_definitions.h"
#include "math/real_math.h"
#include "shaders/shader_definitions.h"
#include "tag_files/tag_group_tags.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\shaders\\old_shader_definitions.cpp"

/* ---------- globals */

shader_effect global_shader_effect_additive =
{
	{
		{ 0 },
		{ 0 },
		_shader_type_effect,
		0
	},
	{
		0,
		_shader_framebuffer_blend_function_add,
		_shader_framebuffer_fade_mode_none,
		0,
		{ 0 },
		{ BITMAP_GROUP_TAG, "", 0, NONE }
	}
};

shader_effect global_shader_effect_alpha_blended =
{
	{
		{ 0 },
		{ 0 },
		_shader_type_effect,
		0
	},
	{
		0,
		_shader_framebuffer_blend_function_alpha_blend,
		_shader_framebuffer_fade_mode_none,
		0,
		{ 0 },
		{ BITMAP_GROUP_TAG, "", 0, NONE }
	}
};

/* ---------- code */

shader *shader_get_and_verify_type(shader const *shader, short shader_type)
{
	match_assert(THIS_FILE, 2447, shader);
	match_assert(THIS_FILE, 2448, shader->base.type==shader_type);

	return (struct shader *)shader;
}
