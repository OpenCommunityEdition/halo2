/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"
#include "cache/cache_files.h"
#include "interface/interface.h"
#include "math/color_math.h"
#include "math/integer_math.h"
#include "math/real_math.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_dynamic_screen_geometry.h"
#include "shaders/shader_definitions.h"
#include "tag_files/tag_groups.h"
#include "text/draw_string.h"

/* ---------- constants */

#define COLOR_TABLE_DEFINITION_TAG 'colo'

/* ---------- types */

struct color_table_color
{
	char name[32];
	real_argb_color real_color;
};

struct color_table
{
	tag_block colors; /* color_table_color */
};

/* ---------- prototypes */

real_argb_color *interface_get_real_argb_color(short interface_color_table_index, short color_index, real_argb_color *color);

/* ---------- code */

long interface_get_tag_index(short interface_tag_index);

argb_color *interface_get_rgb_color(short interface_color_table_index, short color_index, argb_color *color)
{
	real_argb_color real_color;
	interface_get_real_argb_color(interface_color_table_index, color_index, &real_color);

	color->n[0] = (unsigned short)(65535.0f * real_color.n[0]);
	color->n[1] = (unsigned short)(65535.0f * real_color.n[1]);
	color->n[2] = (unsigned short)(65535.0f * real_color.n[2]);
	color->n[3] = (unsigned short)(65535.0f * real_color.n[3]);
	return color;
}

real_argb_color *interface_get_real_argb_color(short interface_color_table_index, short color_index, real_argb_color *color)
{
	long tag_index = interface_get_tag_index(interface_color_table_index);
	color->blue = 1.0f;
	color->green = 1.0f;
	color->red = 1.0f;
	color->alpha = 1.0f;
	if (tag_index != NONE)
	{
		struct color_table *color_table = (struct color_table *)tag_get(COLOR_TABLE_DEFINITION_TAG, tag_index);
		if (color_table->colors.count != 0)
		{
			color_index = (short)(color_index % color_table->colors.count);
			*color = TAG_BLOCK_GET_ELEMENT(&color_table->colors, color_index, color_table_color)->real_color;
		}
	}
	return color;
}

void interface_draw_bitmap(bitmap_data const *bitmap, point2d const *point, real_rectangle2d const *clip, real scale, real theta, real fade)
{
	dynamic_screen_vertex vertices[4];
	rasterizer_dynamic_screen_geometry_parameters parameters;
	pixel32 color32;
	short vertex_index;
	real_rectangle2d default_clip = { 0.0f, 1.0f, 0.0f, 1.0f };
	real sine_theta = sine(theta);
	real cosine_theta = cosine(theta);

	if (clip == NULL)
	{
		clip = &default_clip;
	}

	color32 = ((pixel32)(long)(fade * 255.0f) << 24) | 0xFF0000 | 0xFF00 | 0xFF;

	for (vertex_index = 0; vertex_index < 4; vertex_index++)
	{
		real u = ((vertex_index + 1) & 2) != 0 ? clip->x1 : clip->x0;
		real v = vertex_index > 1 ? clip->y1 : clip->y0;
		real x = ((real)bitmap->width * u - (real)bitmap->registration_point.x) * scale;
		real y = ((real)bitmap->height * v - (real)bitmap->registration_point.y) * scale;

		vertices[vertex_index].position.x = (real)point->x + x * cosine_theta - y * sine_theta;
		vertices[vertex_index].position.y = (real)point->y + x * sine_theta + y * cosine_theta;
		vertices[vertex_index].texcoord.x = u;
		vertices[vertex_index].texcoord.y = v;
		vertices[vertex_index].color = color32;
	}

	csmemset(&parameters, 0, sizeof(parameters));
	parameters.map_texture_scale[0].i = parameters.map_texture_scale[0].j = 1.0f;
	parameters.map_scale[0].i = parameters.map_scale[0].j = 1.0f;
	parameters.meter_parameters = NULL;
	parameters.point_sampled = false;
	parameters.framebuffer_blend_function = _shader_framebuffer_blend_function_alpha_multiply_add;
	parameters.map[0] = bitmap;
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
}

void interface_draw_bitmap_modulated(bitmap_data const *bitmap, point2d const *point, real_rectangle2d const *clip, real scale, real theta, real_argb_color const *modulated_color, short shader_type)
{
	dynamic_screen_vertex vertices[4];
	rasterizer_dynamic_screen_geometry_parameters parameters;
	pixel32 color32;
	short vertex_index;
	real_rectangle2d default_clip = { 0.0f, (real)bitmap->width, 0.0f, (real)bitmap->height };
	real sine_theta = sine(theta);
	real cosine_theta = cosine(theta);

	if (clip == NULL)
	{
		clip = &default_clip;
	}

	color32 = ((pixel32)(long)(modulated_color->alpha * 255.0f) << 24)
		| ((pixel32)(long)(modulated_color->red * 255.0f) << 16)
		| ((pixel32)(long)(modulated_color->green * 255.0f) << 8)
		| (pixel32)(long)(modulated_color->blue * 255.0f);

	for (vertex_index = 0; vertex_index < 4; vertex_index++)
	{
		real u = ((vertex_index + 1) & 2) != 0 ? clip->x1 : clip->x0;
		real v = vertex_index > 1 ? clip->y1 : clip->y0;
		real x = (u - (real)bitmap->registration_point.x) * scale;
		real y = (v - (real)bitmap->registration_point.y) * scale;

		vertices[vertex_index].position.x = (real)point->x + x * cosine_theta - y * sine_theta;
		vertices[vertex_index].position.y = (real)point->y + x * sine_theta + y * cosine_theta;
		vertices[vertex_index].texcoord.x = u;
		vertices[vertex_index].texcoord.y = v;
		vertices[vertex_index].color = color32;
	}

	csmemset(&parameters, 0, sizeof(parameters));
	parameters.map_texture_scale[0].i = parameters.map_texture_scale[0].j = 1.0f;
	parameters.map_scale[0].i = parameters.map_scale[0].j = 1.0f;
	parameters.meter_parameters = NULL;
	parameters.point_sampled = false;
	parameters.framebuffer_blend_function = shader_type;
	parameters.map[0] = bitmap;
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
}

void interface_draw_bitmap_modulated_p32(bitmap_data const *bitmap, point2d const *point, real_rectangle2d const *clip, real scale, real theta, pixel32 modulated_color, short shader_type)
{
	dynamic_screen_vertex vertices[4];
	rasterizer_dynamic_screen_geometry_parameters parameters;
	pixel32 color32;
	short vertex_index;
	real_rectangle2d default_clip = { 0.0f, (real)bitmap->width, 0.0f, (real)bitmap->height };
	real sine_theta = sine(theta);
	real cosine_theta = cosine(theta);

	if (clip == NULL)
	{
		clip = &default_clip;
	}

	color32 = modulated_color;

	for (vertex_index = 0; vertex_index < 4; vertex_index++)
	{
		real u = ((vertex_index + 1) & 2) != 0 ? clip->x1 : clip->x0;
		real v = vertex_index > 1 ? clip->y1 : clip->y0;
		real x = (u - (real)bitmap->registration_point.x) * scale;
		real y = (v - (real)bitmap->registration_point.y) * scale;

		vertices[vertex_index].position.x = (real)point->x + x * cosine_theta - y * sine_theta;
		vertices[vertex_index].position.y = (real)point->y + x * sine_theta + y * cosine_theta;
		vertices[vertex_index].texcoord.x = u;
		vertices[vertex_index].texcoord.y = v;
		vertices[vertex_index].color = color32;
	}

	csmemset(&parameters, 0, sizeof(parameters));
	parameters.map_texture_scale[0].i = parameters.map_texture_scale[0].j = 1.0f;
	parameters.map_scale[0].i = parameters.map_scale[0].j = 1.0f;
	parameters.meter_parameters = NULL;
	parameters.point_sampled = false;
	parameters.framebuffer_blend_function = shader_type;
	parameters.map[0] = bitmap;
	rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
}
