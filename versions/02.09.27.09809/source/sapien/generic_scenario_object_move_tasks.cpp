/* ---------- headers */

#include "stdafx.h"
#include "sapien/generic_scenario_object_move_tasks.h"
#include "sapien/create_tool_interface.h"
#include "sapien/game_view_interface.h"
#include "sapien/scenario_object_collection.h"
#include "math/real_math.h"

/* ---------- constants */

#define THIS_FILE ".\\generic_scenario_object_move_tasks.cpp"

/* ---------- code */

real find_closest_point_to_ray_from_ray(real_point3d const *point0, real_vector3d const *vector0, real_point3d const *point1, real_vector3d const *vector1)
{
	real_vector3d offset;
	real_vector3d normal;
	real_vector3d offset_normal;

	vector_from_points3d(point1, point0, &offset);
	cross_product3d(vector1, vector0, &normal);
	cross_product3d(&offset, vector1, &offset_normal);

	return dot_product3d(&offset_normal, &normal) / magnitude_squared3d(&normal);
}

void generic_free_move_task::move_to(create_tool_interface *tool, point2d const &point)
{
	real_point3d origin;
	real_vector3d direction;

	global_game_view->inverse_transform_screen_point(point, &origin, &direction);
	m_collection.move_selected_objects_to_position(origin, direction, tool->get_focus_index(), tool->get_selected_items());
}

generic_translate_task::generic_translate_task(scenario_object_collection &collection) :
	m_collection(collection)
{
}

void generic_translate_task::set_axis(long axis)
{
	m_axis = axis;
}

void generic_rotate_task::set_plane(long plane)
{
	m_plane = plane;
	m_world_space = false;
}

void generic_rotate_task::set_world_plane(long plane)
{
	m_plane = plane;
	m_world_space = true;
}

void generic_translate_task::initialize(create_tool_interface *tool, point2d const &point)
{
	long focus_index = tool->get_focus_index();
	real_vector3d axis;
	real_quaternion basis;
	real_point3d position;
	real_point3d origin;
	real_vector3d direction;

	csmemset(&axis, 0, sizeof(axis));
	axis.n[m_axis] = 1.0f;
	m_collection.active_basis_from_index(focus_index, &basis);
	bool has_position = m_collection.position_from_index(focus_index, &position);
	match_warn(THIS_FILE, 78, has_position);
	quaternion_transform_point(&basis, (real_point3d const *)&axis, (real_point3d *)&axis);
	global_game_view->inverse_transform_screen_point(point, &origin, &direction);
	m_initial_distance = find_closest_point_to_ray_from_ray(&position, &axis, &origin, &direction);
}

void generic_translate_task::move_to(create_tool_interface *tool, point2d const &point)
{
	long focus_index = tool->get_focus_index();
	real_vector3d axis;
	real_quaternion basis;
	real_point3d position;
	real_point3d origin;
	real_vector3d direction;
	real distance;

	csmemset(&axis, 0, sizeof(axis));
	axis.n[m_axis] = 1.0f;
	m_collection.active_basis_from_index(focus_index, &basis);
	bool has_position = m_collection.position_from_index(focus_index, &position);
	match_warn(THIS_FILE, 106, has_position);
	quaternion_transform_point(&basis, (real_point3d const *)&axis, (real_point3d *)&axis);
	global_game_view->inverse_transform_screen_point(point, &origin, &direction);
	distance = find_closest_point_to_ray_from_ray(&position, &axis, &origin, &direction);
	tool->move_selected_objects_along_axis(distance - m_initial_distance, m_axis, basis);
	point_from_line3d(&position, &axis, distance, &m_position);
}

void generic_translate_task::debug_render()
{
}

generic_rotate_task::generic_rotate_task(scenario_object_collection &collection) :
	m_collection(collection)
{
}

void generic_rotate_task::calculate_planar_vector(point2d const &point, real_vector3d *vector)
{
	real_point3d origin;
	real_vector3d direction;
	real_point3d intersection;

	match_assert(THIS_FILE, 225, vector);

	global_game_view->inverse_transform_screen_point(point, &origin, &direction);
	point_from_line3d(&origin, &direction, vector_intersect_plane3d(&origin, &direction, &m_rotation_plane), &intersection);
	vector_from_points3d(&m_center, &intersection, vector);
}

generic_free_move_task::generic_free_move_task(scenario_object_collection &collection) :
	m_collection(collection)
{
}

void generic_free_move_task::initialize(create_tool_interface *tool, point2d const &point)
{
}

void generic_rotate_task::initialize(create_tool_interface *tool, point2d const &point)
{
	long focus_index = tool->get_focus_index();
	real_vector3d axis;
	real_quaternion basis;

	csmemset(&axis, 0, sizeof(axis));
	axis.n[(m_plane + 2) % 3] = 1.0f;

	if (!m_world_space)
	{
		m_collection.active_basis_from_index(focus_index, &basis);
		quaternion_transform_point(&basis, (real_point3d const *)&axis, (real_point3d *)&axis);
		normalize3d(&axis);
	}

	m_collection.position_from_index(focus_index, &m_center);
	plane3d_from_point_and_normal(&m_rotation_plane, &m_center, &axis);
	calculate_planar_vector(point, &m_planar_vector);
}

void generic_rotate_task::move_to(create_tool_interface *tool, point2d const &point)
{
	real_vector3d planar_vector;

	calculate_planar_vector(point, &planar_vector);

	if (normalize3d(&planar_vector) != 0.0f)
	{
		real angle = angle_between_vectors3d(&m_planar_vector, &planar_vector);
		real_vector3d normal;
		real_vector3d axis;

		cross_product3d(&m_planar_vector, &planar_vector, &normal);
		normalize3d(&normal);

		if (dot_product3d(&normal, &m_rotation_plane.n) < 0.0f)
		{
			angle = -angle;
		}

		csmemset(&axis, 0, sizeof(axis));
		axis.n[(m_plane + 2) % 3] = 1.0f;
		m_collection.rotate_selected_objects_with_vector_and_angle(axis, angle, tool->get_selected_items(), m_world_space);
		m_planar_vector = planar_vector;
	}
}
