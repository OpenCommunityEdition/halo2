/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"
#include "interface/user_interface_utilities.h"
#include "math/integer_math.h"
#include "math/real_math.h"
#include "rasterizer/rasterizer.h"
#include "rasterizer/rasterizer_dynamic_screen_geometry.h"
#include "shaders/shader_definitions.h"
#include "text/draw_string.h"
#include <math.h>

/* ---------- public code */

void center_rectangle2d_horizontal(rectangle2d *a, rectangle2d const *b)
{
	short wa = a->x1 - a->x0;
	short wb = b->x1 - b->x0;

	a->x0 = b->x0 + (wb >> 1) - (wa >> 1);
	a->x1 = a->x0 + wa;
}

void center_rectangle2d_vertical(rectangle2d *a, rectangle2d const *b)
{
	short ha = a->y1 - a->y0;
	short hb = b->y1 - b->y0;

	a->y0 = b->y0 + (hb >> 1) - (ha >> 1);
	a->y1 = a->y0 + ha;
}

void center_rectangle2d(rectangle2d *a, rectangle2d const *b)
{
	center_rectangle2d_horizontal(a, b);
	center_rectangle2d_vertical(a, b);
}

void draw_bitmap_in_rect_halo1(bitmap_data *bitmap, rectangle2d *rect, rectangle2d *bitmap_rect, rectangle2d *clip_rect, dword argb, rasterizer_dynamic_screen_geometry_parameters *multitexture_params, bool no_plasma_unused)
{
	if (bitmap != NULL && rect != NULL)
	{
		short vertex_index;
		real_point2d points[4];
		short width;
		short height;
		short true_width;
		short true_height;
		short used_width;
		short used_height;
		dynamic_screen_vertex vertices[4];
		rasterizer_dynamic_screen_geometry_parameters parameters;
		rectangle2d temp;
		real u[2];
		real v[2];

		if (bitmap_rect == NULL)
		{
			temp.x0 = 0;
			temp.y0 = 0;
			temp.x1 = bitmap->width;
			temp.y1 = bitmap->height;
			bitmap_rect = &temp;
		}

		width = rect->x1 - rect->x0;
		height = rect->y1 - rect->y0;
		true_width = bitmap->width;
		true_height = bitmap->height;
		used_width = bitmap_rect->x1 - bitmap_rect->x0;
		used_height = bitmap_rect->y1 - bitmap_rect->y0;

		points[0].x = (real)rect->x0;
		points[0].y = (real)rect->y0;
		points[1].x = (real)(rect->x0 + width);
		points[1].y = (real)rect->y0;
		points[2].x = (real)(rect->x0 + width);
		points[2].y = (real)(rect->y0 + height);
		points[3].x = (real)rect->x0;
		points[3].y = (real)(rect->y0 + height);

		if (clip_rect != NULL)
		{
			if (clip_rect->x0 > rect->x0)
			{
				points[3].x = (real)clip_rect->x0;
				points[0].x = points[3].x;
			}
			if (clip_rect->x1 < rect->x1)
			{
				points[2].x = (real)clip_rect->x1;
				points[1].x = points[2].x;
			}
			if (clip_rect->y0 > rect->y0)
			{
				points[1].y = (real)clip_rect->y0;
				points[0].y = points[1].y;
			}
			if (clip_rect->y1 < rect->y1)
			{
				points[3].y = (real)clip_rect->y1;
				points[2].y = points[3].y;
			}
		}

		u[0] = v[0] = 0.0f;
		u[1] = (real)used_width / MAX(1.0f, (real)true_width);
		u[1] = CEILING(u[1], 1.0f);
		v[1] = (real)used_height / MAX(1.0f, (real)true_height);
		v[1] = CEILING(v[1], 1.0f);

		if (TEST_BIT(bitmap->flags, _bitmap_linear_bit))
		{
			real surface_width = (real)bitmap->width;
			real surface_height = (real)bitmap->height;

			u[0] *= surface_width;
			u[1] *= surface_width;
			v[0] *= surface_height;
			v[1] *= surface_height;
		}

		for (vertex_index = 0; vertex_index < 4; vertex_index++)
		{
			vertices[vertex_index].color = argb;
			vertices[vertex_index].texcoord.x = vertex_index % 3 != 0 ? u[1] : u[0];
			vertices[vertex_index].texcoord.y = vertex_index > 1 ? v[1] : v[0];
			vertices[vertex_index].position = points[vertex_index];
		}

		csmemset(&parameters, 0, sizeof(parameters));
		parameters.map_texture_scale[0].i = parameters.map_texture_scale[0].j = 1.0f;
		parameters.map_scale[0].i = parameters.map_scale[0].j = 1.0f;
		parameters.meter_parameters = NULL;
		parameters.point_sampled = false;
		parameters.framebuffer_blend_function = _shader_framebuffer_blend_function_alpha_blend;
		parameters.map[0] = bitmap;

		rasterizer_psuedo_dynamic_screen_quad_draw(&parameters, vertices);
	}
}
