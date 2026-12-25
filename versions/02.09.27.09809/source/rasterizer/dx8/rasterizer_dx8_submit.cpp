/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/system_headers.h"
#include "rasterizer/xbox/rasterizer_xbox_shader_submit_new.h"
#include "rasterizer/xbox/rasterizer_xbox_visible_section.h"
#include "render/render_layers.h"
#include "render/render_primitive.h"
#include "render/render_visible_geometry.h"
#include "shaders/shader_definitions.h"
#include "shaders/shader_postprocess_definitions.h"

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\rasterizer\\dx8\\rasterizer_dx8_submit.cpp"

/* ---------- code */

bool rasterizer_get_shader_level_of_detail(long shader_index, real screen_pixels, long shader_level_of_detail_bias, long *level_of_detail_index)
{
	match_assert(THIS_FILE, 102, level_of_detail_index!=NULL);
	*level_of_detail_index = 0;

	return true;
}

bool rasterizer_visible_section_part_build(
	long shader_index,
	short primitive_list_index,
	long level_of_detail,
	long layer_index,
	long pass_index,
	long user_data,
	s_rendered_geometry *geometry)
{
	bool success;

	render_visible_geometry_get_section((short)(user_data >> 8));

	success = true;
	geometry->geometry_type = (byte)NONE;
	geometry->pass_implementation = NULL;
	geometry->extern_info = NULL;
	geometry->vertex_shader_class = 0;
	geometry->primary_sort_key = (word)NONE;
	geometry->secondary_sort_key = (unsigned long)NONE;

	if (layer_index != _render_layer_texaccum && layer_index != _render_layer_transparent)
	{
		success = !TEST_BIT(shader_get_available_layers(shader_index, 0), _render_layer_texaccum);
	}

	if (layer_index == _render_layer_overlay)
	{
		success = false;
	}

	return success;
}
