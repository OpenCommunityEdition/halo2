/* ---------- headers */

#include "stdafx.h"
#include "simple_marker_renderer.h"

#include "render/old_render_debug.h"
#include "sapien/create_tool_old_markers.h"
#include "sapien/render_z_fail_primitives.h"
#include "math/real_math.h"

#include <algorithm>

/* ---------- constants */

#define THIS_FILE "simple_marker_renderer.cpp"

/* ---------- types */

typedef void (*marker_render_function)(marker_renderer const *renderer, real_quaternion const *orientation, real_point3d const *camera_position, real_point3d const *position, real scale, real_argb_color const *color, long marker_index, bool hilighted);

/* ---------- globals */

static real const idle_marker_brightness = 0.45f;
static real const idle_hilighted_marker_brightness = 0.7f;
static real const selected_marker_brightness = 0.85f;
static real const selected_hilighted_marker_brightness = 1.0f;

static real_argb_color const marker_colors[NUMBER_OF_MARKERS] =
{
	{ 1.0f, 1.0f, 1.0f, 1.0f },
	{ 1.0f, 1.0f, 0.5f, 0.0f },
	{ 1.0f, 0.0f, 1.0f, 0.5f },
	{ 1.0f, 0.5f, 0.0f, 1.0f },
	{ 1.0f, 0.707f, 0.707f, 0.0f },
	{ 1.0f, 0.707f, 0.0f, 0.707f },
	{ 1.0f, 0.0f, 0.707f, 0.707f }
};

/* ---------- code */

void render_debug_quad(real_point3d const *position, real_rgb_color const *rgb, bool selected, bool filled, real size)
{
	real_point3d points[4];
	real_argb_color color;

	match_assert(THIS_FILE, 19, position);
	match_assert(THIS_FILE, 20, rgb);

	color.alpha = 1.0f;
	color.rgb = *rgb;
	std::fill(points, points + NUMBEROF(points), *position);

	points[0].x -= size;
	points[0].y -= size;
	points[1].x += size;
	points[1].y -= size;
	points[2].x += size;
	points[2].y += size;
	points[3].x -= size;
	points[3].y += size;

	if (filled || selected)
	{
		color.alpha = filled && selected ? 1.0f : 0.5f;
		OLD_render_debug_quadrilateral(true, &points[0], &points[1], &points[2], &points[3], &color);
	}
	else
	{
		OLD_render_debug_polygon_edges(points, NUMBEROF(points), &color);
	}
}

void render_simple_marker(real_point3d const &position, real_quaternion const &orientation, real scale, real_point3d const &camera_position, unsigned long marker_flags, long hilight_marker, bool selected, bool hilighted)
{
	real_argb_color colors[NUMBER_OF_MARKERS];
	long marker_index;

	csmemcpy(colors, marker_colors, sizeof(colors));
	for (marker_index = 0; marker_index < NUMBER_OF_MARKERS; marker_index++)
	{
		if (selected)
		{
			if (hilighted && marker_index == hilight_marker)
			{
				colors[marker_index].red *= selected_hilighted_marker_brightness;
				colors[marker_index].green *= selected_hilighted_marker_brightness;
				colors[marker_index].blue *= selected_hilighted_marker_brightness;
			}
			else
			{
				colors[marker_index].red *= selected_marker_brightness;
				colors[marker_index].green *= selected_marker_brightness;
				colors[marker_index].blue *= selected_marker_brightness;
			}
		}
		else
		{
			if (hilighted && marker_index == hilight_marker)
			{
				colors[marker_index].red *= idle_hilighted_marker_brightness;
				colors[marker_index].green *= idle_hilighted_marker_brightness;
				colors[marker_index].blue *= idle_hilighted_marker_brightness;
			}
			else
			{
				colors[marker_index].red *= idle_marker_brightness;
				colors[marker_index].green *= idle_marker_brightness;
				colors[marker_index].blue *= idle_marker_brightness;
			}
		}
	}

	marker_render_function render_functions[NUMBER_OF_MARKERS] =
	{
		render_marker_center,
		render_marker_axis,
		render_marker_axis,
		render_marker_axis,
		render_marker_plane,
		render_marker_plane,
		render_marker_plane
	};
	z_fail_transparent_marker_renderer renderer;

	for (marker_index = NUMBER_OF_MARKERS - 1; marker_index >= 0; marker_index--)
	{
		if (TEST_FLAG(marker_flags, marker_index))
		{
			render_functions[marker_index](&renderer, &orientation, &camera_position, &position, scale, &colors[marker_index], marker_index, hilighted && hilight_marker == marker_index);
		}
	}
}
