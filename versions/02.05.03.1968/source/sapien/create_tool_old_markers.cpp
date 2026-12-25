/* ---------- headers */

#include "stdafx.h"
#include "math/real_math.h"
#include "create_tool_old_markers.h"

#include "blam_cpp_to_c_thunks.h"
#include "create_tool_cursor.h"
#include "create_tool_handler.h"
#include "cseries/profile.h"
#include "render/old_render_debug.h"

/* ---------- globals */

static real_argb_color disabled_marker_color = { 1.0f, 0.3f, 0.3f, 0.3f };

default_marker_renderer global_marker_renderer;

/* ---------- code */

void render_marker_center(marker_renderer const *renderer, real_quaternion const *rotation, real_point3d const *camera_position, real_point3d const *position, real size, real_argb_color const *color, long marker, bool selected)
{
	profile_function_enter(editor_render_center_marker);

	if (!marker_config.center_position)
	{
		color = &disabled_marker_color;
	}

	if (!renderer)
	{
		renderer = &global_marker_renderer;
	}

	renderer->render_handle(*position, marker_config.center_handle_size / marker_config.axis_length * size, marker_config.center_handle_size, *color, selected);

	profile_function_exit(editor_render_center_marker);
}

void render_marker_axis(marker_renderer const *renderer, real_quaternion const *rotation, real_point3d const *camera_position, real_point3d const *position, real size, real_argb_color const *color, long marker, bool selected)
{
	profile_function_enter(editor_render_axis_marker);

	real_point3d end_point;

	if (!renderer)
	{
		renderer = &global_marker_renderer;
	}

	set_real_point3d(&end_point, 0.0f, 0.0f, 0.0f);
	end_point.n[marker - _marker_axis_x] = editor_get_world_size(*position, size, marker_config.axis_length);
	quaternion_transform_point(rotation, &end_point, &end_point);
	end_point.x += position->x;
	end_point.y += position->y;
	end_point.z += position->z;

	renderer->render_line(*position, end_point, *color);
	renderer->render_handle(end_point, marker_config.axis_handle_size / marker_config.axis_length * size, marker_config.axis_handle_size, *color, selected);

	profile_function_exit(editor_render_axis_marker);
}

void render_marker_plane(marker_renderer const *renderer, real_quaternion const *rotation, real_point3d const *camera_position, real_point3d const *position, real size, real_argb_color const *color, long marker, bool selected)
{
	profile_function_enter(editor_render_plane_marker);

	if (!marker_config.rotation)
	{
		color = &disabled_marker_color;
	}

	if (!renderer)
	{
		renderer = &global_marker_renderer;
	}

	long axis0 = marker - _marker_plane_xy;
	long axis1 = (marker - _marker_axis_z) % 3;
	real length = editor_get_world_size(*position, size, marker_config.axis_length) / sqrt(2.0);
	real_point3d corner = { 0.0f, 0.0f, 0.0f };
	real_point3d axis_points[3] =
	{
		{ length, 0.0f, 0.0f },
		{ 0.0f, length, 0.0f },
		{ 0.0f, 0.0f, length }
	};

	corner.n[axis0] = length;
	corner.n[axis1] = length;

	quaternion_transform_point(rotation, &corner, &corner);

	quaternion_transform_point(rotation, &axis_points[axis0], &axis_points[axis0]);
	quaternion_transform_point(rotation, &axis_points[axis1], &axis_points[axis1]);

	add_vectors3d((real_vector3d const *)&axis_points[axis0], (real_vector3d const *)position, (real_vector3d *)&axis_points[axis0]);
	add_vectors3d((real_vector3d const *)&axis_points[axis1], (real_vector3d const *)position, (real_vector3d *)&axis_points[axis1]);
	add_vectors3d((real_vector3d const *)&corner, (real_vector3d const *)position, (real_vector3d *)&corner);

	real scale = selected ? marker_config.selected_plane_scale : 1.0f;

	hack_vectors_interpolate((real_vector3d const *)&corner, (real_vector3d const *)&axis_points[axis0], scale * marker_config.plane_interpolation, (real_vector3d *)&axis_points[axis0]);
	hack_vectors_interpolate((real_vector3d const *)&corner, (real_vector3d const *)&axis_points[axis1], scale * marker_config.plane_interpolation, (real_vector3d *)&axis_points[axis1]);

	renderer->render_triangle(corner, axis_points[axis0], axis_points[axis1], *color);

	profile_function_exit(editor_render_plane_marker);
}

void default_marker_renderer::render_handle(real_point3d const &position, real size, real maximum_size, real_argb_color const &color, bool selected) const
{
	real world_size = editor_get_world_size(position, size, maximum_size);
	real_rectangle3d bounds;

	bounds.x0 = position.x - world_size;
	bounds.x1 = position.x + world_size;
	bounds.y0 = position.y - world_size;
	bounds.y1 = position.y + world_size;
	bounds.z0 = position.z - world_size;
	bounds.z1 = position.z + world_size;

	(selected ? OLD_render_debug_box : OLD_render_debug_box_outline)(true, &bounds, &color);
}

void default_marker_renderer::render_line(real_point3d const &point0, real_point3d const &point1, real_argb_color const &color) const
{
	OLD_render_debug_line(true, &point0, &point1, &color);
}

void default_marker_renderer::render_triangle(real_point3d const &point0, real_point3d const &point1, real_point3d const &point2, real_argb_color const &color) const
{
	OLD_render_debug_triangle(true, &point0, &point1, &point2, &color);
}
