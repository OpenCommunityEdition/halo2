/* ---------- headers */

#include "stdafx.h"
#include "math/real_math.h"
#include "sapien/create_tool_old_markers.h"

#include "sapien/blam_cpp_to_c_thunks.h"
#include "sapien/create_tool_cursor.h"
#include "sapien/create_tool_handler.h"
#include "cseries/profile.h"
#include "render/render_debug.h"

/* ---------- constants */

/* An axis that points at the camera and a plane that is seen from its side are hidden. */
static real const k_minimum_axis_marker_angle = 15.0f * _pi / 180.0f;
static real const k_maximum_plane_marker_angle = 75.0f * _pi / 180.0f;

/* ---------- prototypes */

inline real fast_abs(real x);

/* ---------- globals */

static real_argb_color disabled_marker_color = { 1.0f, 0.3f, 0.3f, 0.3f };

default_marker_renderer global_marker_renderer;

/* ---------- code */

void render_marker_center(marker_renderer const *renderer, real_quaternion const *rotation, real_point3d const *camera_position, real_point3d const *position, real size, real_argb_color const *color, long marker, bool selected)
{
	static profile_section profile_section_editor_render_center_marker = { "editor_render_center_marker", NONE, true };

	profile_enter(profile_section_editor_render_center_marker);

	if (!marker_config.center_position)
	{
		color = &disabled_marker_color;
	}

	if (!renderer)
	{
		renderer = &global_marker_renderer;
	}

	renderer->render_handle(*position, marker_config.center_handle_size / marker_config.axis_length * size, marker_config.center_handle_size, *color, selected);

	profile_exit(profile_section_editor_render_center_marker);
}

void render_marker_axis(marker_renderer const *renderer, real_quaternion const *rotation, real_point3d const *camera_position, real_point3d const *position, real size, real_argb_color const *color, long marker, bool selected)
{
	static profile_section profile_section_editor_render_axis_marker = { "editor_render_axis_marker", NONE, true };

	profile_enter(profile_section_editor_render_axis_marker);

	real_point3d end_point;
	real_vector3d view_direction;

	if (!renderer)
	{
		renderer = &global_marker_renderer;
	}

	set_real_point3d(&end_point, 0.0f, 0.0f, 0.0f);
	end_point.n[marker - _marker_axis_x] = editor_get_world_size(*position, size, marker_config.axis_length);
	quaternion_transform_point(rotation, &end_point, &end_point);

	vector_from_points3d(camera_position, position, &view_direction);
	normalize3d(&view_direction);

	if (selected || sin(angle_between_vectors3d(&view_direction, (real_vector3d const *)&end_point)) > sin(k_minimum_axis_marker_angle))
	{
		end_point.x += position->x;
		end_point.y += position->y;
		end_point.z += position->z;

		renderer->render_line(*position, end_point, *color);
		renderer->render_handle(end_point, marker_config.axis_handle_size / marker_config.axis_length * size, marker_config.axis_handle_size, *color, selected);
	}

	profile_exit(profile_section_editor_render_axis_marker);
}

void render_marker_plane(marker_renderer const *renderer, real_quaternion const *rotation, real_point3d const *camera_position, real_point3d const *position, real size, real_argb_color const *color, long marker, bool selected)
{
	static profile_section profile_section_editor_render_plane_marker = { "editor_render_plane_marker", NONE, true };

	profile_enter(profile_section_editor_render_plane_marker);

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
	real length = editor_get_world_size(*position, size, marker_config.axis_length);
	real_vector3d normal = { 0.0f, 0.0f, 0.0f };
	real_vector3d view_direction;

	vector_from_points3d(camera_position, position, &view_direction);
	normalize3d(&view_direction);

	normal.n[(marker - _marker_axis_y) % 3] = 1.0f;
	quaternion_transform_point(rotation, (real_point3d const *)&normal, (real_point3d *)&normal);

	if (selected || fast_abs(cos(angle_between_vectors3d(&view_direction, &normal))) > cos(k_maximum_plane_marker_angle))
	{
		real side_length = length * 0.70710677f;
		real_point3d corner = { 0.0f, 0.0f, 0.0f };
		real_point3d axis_points[3] =
		{
			{ side_length, 0.0f, 0.0f },
			{ 0.0f, side_length, 0.0f },
			{ 0.0f, 0.0f, side_length }
		};

		corner.n[axis0] = side_length;
		corner.n[axis1] = side_length;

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
	}

	profile_exit(profile_section_editor_render_plane_marker);
}

void render_marker_horizontal_plane(marker_renderer const *renderer, real_quaternion const *rotation, real_point3d const *camera_position, real_point3d const *position, real size, real_argb_color const *color, long marker, bool selected)
{
	static profile_section profile_section_editor_render_plane_marker = { "editor_render_plane_marker", NONE, true };

	profile_enter(profile_section_editor_render_plane_marker);

	real_vector3d view_direction;

	if (!marker_config.rotation)
	{
		color = &disabled_marker_color;
	}

	if (!renderer)
	{
		renderer = &global_marker_renderer;
	}

	vector_from_points3d(camera_position, position, &view_direction);
	normalize3d(&view_direction);

	if (selected || fast_abs(cos(angle_between_vectors3d(&view_direction, global_up3d))) > cos(k_maximum_plane_marker_angle))
	{
		real side_length = editor_get_world_size(*position, size, marker_config.axis_length) * 0.70710677f;
		real_point3d corner = { 0.0f, 0.0f, 0.0f };
		real_point3d axis_points[2] =
		{
			{ side_length, 0.0f, 0.0f },
			{ 0.0f, side_length, 0.0f }
		};

		corner.x = side_length;
		corner.y = side_length;
		real_matrix4x3 matrix;

		matrix4x3_rotation_from_quaternion(&matrix, rotation);
		matrix4x3_rotation_from_angles(&matrix, signed_angle_between_vectors2d(global_left2d, (real_vector2d const *)&matrix.left), 0.0f, 0.0f);

		matrix4x3_transform_point(&matrix, &corner, &corner);
		matrix4x3_transform_point(&matrix, &axis_points[0], &axis_points[0]);
		matrix4x3_transform_point(&matrix, &axis_points[1], &axis_points[1]);

		add_vectors3d((real_vector3d const *)&axis_points[0], (real_vector3d const *)position, (real_vector3d *)&axis_points[0]);
		add_vectors3d((real_vector3d const *)&axis_points[1], (real_vector3d const *)position, (real_vector3d *)&axis_points[1]);
		add_vectors3d((real_vector3d const *)&corner, (real_vector3d const *)position, (real_vector3d *)&corner);

		real scale = selected ? marker_config.selected_plane_scale : 1.0f;

		hack_vectors_interpolate((real_vector3d const *)&corner, (real_vector3d const *)&axis_points[0], scale * marker_config.plane_interpolation, (real_vector3d *)&axis_points[0]);
		hack_vectors_interpolate((real_vector3d const *)&corner, (real_vector3d const *)&axis_points[1], scale * marker_config.plane_interpolation, (real_vector3d *)&axis_points[1]);

		renderer->render_triangle(corner, axis_points[0], axis_points[1], *color);
	}

	profile_exit(profile_section_editor_render_plane_marker);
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

	(selected ? render_debug_box : render_debug_box_outline)(true, &bounds, &color);
}

void default_marker_renderer::render_line(real_point3d const &point0, real_point3d const &point1, real_argb_color const &color) const
{
	render_debug_line(true, &point0, &point1, &color);
}

void default_marker_renderer::render_triangle(real_point3d const &point0, real_point3d const &point1, real_point3d const &point2, real_argb_color const &color) const
{
	render_debug_triangle(true, &point0, &point1, &point2, &color);
}

inline real fast_abs(real x)
{
	*(unsigned long *)&x &= 0x7fffffff;

	return x;
}
