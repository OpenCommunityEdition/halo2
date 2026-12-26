/* ---------- headers */

#include "stdafx.h"
#include "sapien/scenario_object_pickers.h"
#include "cseries/cseries.h"
#include "math/color_math.h"
#include "memory/array.h"
#include "objects/object_definitions.h"
#include "objects/object_placement.h"
#include "objects/object_scenario_definitions.h"
#include "render/render_debug.h"
#include "sapien/bit_vector.h"
#include "sapien/create_tool_interface.h"
#include "sapien/editor_facade.h"
#include "sapien/game_view_interface.h"
#include "sapien/scenario_object_collection.h"
#include "sapien/simple_move_tasks.h"
#include "sapien/tag_block_interface.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "sound/sound_manager.h"
#include "sound/sound_scenery.h"

/* ---------- constants */

#define MINIMUM_SPAWN_AREA_SIZE 0.001f
#define MINIMUM_OBJECT_SCALE 0.001f

/* the pickers of c_spawn_area_picker */
enum
{
	_picker_lower_height = 0,
	_picker_upper_height,
	_picker_inner_radius,
	_picker_outer_radius
};

/* the picker of c_scenario_sound_scenery_picker */
enum
{
	_picker_sound_scenery_height = 0
};

/* the picker of c_scenario_placement_object_picker */
enum
{
	_picker_object_scale = 0
};

/* ---------- structures */

/* one of the two heights or radii of a spawn zone; the other one limits it */
typedef real s_static_spawn_zone::*t_spawn_zone_value;

/* ---------- classes */

class c_scenario_object_scale_picker : public c_scenario_object_picker
{
public:
	virtual bool hit_test(s_picker_object_reference const &object, s_picker_ray const &ray, long type, real_point3d *hit_point);
};

class c_sound_scenery_height_picker : public c_scenario_object_picker
{
public:
	virtual bool hit_test(s_picker_object_reference const &object, s_picker_ray const &ray, long type, real_point3d *hit_point);
};

class c_sound_scenery_height_move_task : public create_tool_default_move_task
{
public:
	c_sound_scenery_height_move_task(scenario_object_collection *collection) :
		m_collection(collection)
	{
	}

	virtual void initialize(create_tool_interface *tool, point2d const &screen_point);
	virtual void move_to(create_tool_interface *tool, point2d const &screen_point);

private:
	scenario_object_collection *m_collection;
	simple_axis_translate_task m_translate_task;
	real m_offset;
	array_template<real> m_initial_heights;
};

class c_scenario_object_scale_move_task : public create_tool_default_move_task
{
public:
	c_scenario_object_scale_move_task(scenario_object_collection *collection) :
		m_collection(collection)
	{
	}

	virtual void initialize(create_tool_interface *tool, point2d const &screen_point);
	virtual void move_to(create_tool_interface *tool, point2d const &screen_point);

private:
	real get_distance_from_center(create_tool_interface *tool, point2d const &screen_point) const;

	scenario_object_collection *m_collection;
	array_template<real> m_initial_scales;
	real m_initial_distance;
};

class c_spawn_area_radius_picker : public c_scenario_object_picker
{
public:
	c_spawn_area_radius_picker(t_spawn_zone_value radius) :
		m_radius(radius)
	{
	}

	virtual bool hit_test(s_picker_object_reference const &object, s_picker_ray const &ray, long type, real_point3d *hit_point);

private:
	t_spawn_zone_value m_radius;
};

class c_spawn_area_height_picker : public c_scenario_object_picker
{
public:
	c_spawn_area_height_picker(bool upper, t_spawn_zone_value height, t_spawn_zone_value limit) :
		m_height(height),
		m_limit(limit),
		m_upper(upper)
	{
	}

	virtual bool hit_test(s_picker_object_reference const &object, s_picker_ray const &ray, long type, real_point3d *hit_point);

private:
	real_point3d m_unused;
	t_spawn_zone_value m_height;
	t_spawn_zone_value m_limit;
	bool m_upper;
};

class c_spawn_area_height_move_task : public create_tool_default_move_task
{
public:
	c_spawn_area_height_move_task(scenario_object_collection *collection, bool upper, t_spawn_zone_value height, t_spawn_zone_value limit) :
		m_collection(collection),
		m_upper(upper),
		m_height(height),
		m_limit(limit)
	{
	}

	virtual void initialize(create_tool_interface *tool, point2d const &screen_point);
	virtual void move_to(create_tool_interface *tool, point2d const &screen_point);

private:
	scenario_object_collection *m_collection;
	simple_axis_translate_task m_translate_task;
	real m_offset;
	array_template<real> m_initial_heights;
	bool m_upper;
	t_spawn_zone_value m_height;
	t_spawn_zone_value m_limit;
};

class c_spawn_area_radius_move_task : public create_tool_default_move_task
{
public:
	c_spawn_area_radius_move_task(scenario_object_collection *collection, bool outer, t_spawn_zone_value radius, t_spawn_zone_value limit) :
		m_collection(collection),
		m_outer(outer),
		m_radius(radius),
		m_limit(limit)
	{
	}

	virtual void initialize(create_tool_interface *tool, point2d const &screen_point);
	virtual void move_to(create_tool_interface *tool, point2d const &screen_point);

private:
	real_vector3d *get_vector_to_center(create_tool_interface *tool, point2d const &screen_point, real_vector3d *vector) const;

	scenario_object_collection *m_collection;
	real_point3d m_center;
	real_vector3d m_initial_vector;
	real_plane3d m_plane;
	array_template<real> m_initial_radii;
	bool m_outer;
	t_spawn_zone_value m_radius;
	t_spawn_zone_value m_limit;
};

/* ---------- code */

bool scenario_object_get_bounding_center(scenario *scenario, s_scenario_object const *scenario_object, real_point3d *center)
{
	object_definition const *definition = scenario_object_get_object_definition(scenario, scenario_object);

	if (definition)
	{
		real_matrix4x3 matrix;

		matrix4x3_rotation_from_angles(&matrix, scenario_object->object.rotation.yaw, scenario_object->object.rotation.pitch, scenario_object->object.rotation.roll);
		matrix.position = scenario_object->object.position;
		matrix4x3_transform_point(&matrix, &definition->object.bounding_offset, center);
	}

	return definition != NULL;
}

c_scenario_sound_scenery_picker::c_scenario_sound_scenery_picker(scenario_object_collection &collection) :
	m_collection(collection)
{
	set_picker(_picker_sound_scenery_height, new c_sound_scenery_height_picker, new c_sound_scenery_height_move_task(&collection));
}

bool c_scenario_sound_scenery_picker::get_render_sphere(long object_index, real_point3d *center, real *radius) const
{
	return false;
}

void c_scenario_sound_scenery_picker::render_object(long object_index, real_point3d const &camera_position, long selected_type, bool selected, bool highlighted) const
{
	s_scenario_sound_scenery const *sound_scenery = (s_scenario_sound_scenery const *)m_collection.get_block()->get_element(object_index);
	sound_scenery_definition const *definition = (sound_scenery_definition const *)scenario_object_get_object_definition(global_scenario_get(), (s_scenario_object const *)sound_scenery);

	if (definition)
	{
		real minimum_distance = sound_scenery->sound_scenery.override_minimum_distance > 0.0f ? sound_scenery->sound_scenery.override_minimum_distance : definition->sound_scenery.runtime_minimum_distance;
		real maximum_distance = sound_scenery->sound_scenery.override_maximum_distance > 0.0f ? sound_scenery->sound_scenery.override_maximum_distance : definition->sound_scenery.runtime_maximum_distance;
		real inner_cone_angle = sound_scenery->sound_scenery.override_inner_cone_angle > 0.0f ? sound_scenery->sound_scenery.override_inner_cone_angle : definition->sound_scenery.runtime_inner_cone_angle;
		real outer_cone_angle = sound_scenery->sound_scenery.override_outer_cone_angle > 0.0f ? sound_scenery->sound_scenery.override_outer_cone_angle : definition->sound_scenery.runtime_outer_cone_angle;
		game_object_orientation orientation;

		m_collection.orientation_from_index(object_index, &orientation);

		real_argb_color const *minimum_color = NULL;
		real_argb_color const *maximum_color = NULL;

		switch (sound_scenery->sound_scenery.volume_type)
		{
			case _sound_volume_sphere:
				if (selected || highlighted)
				{
					minimum_color = global_real_argb_orange;
					maximum_color = global_real_argb_red;
				}
				break;

			case _sound_volume_cylinder:
				if (selected_type == _picker_sound_scenery_height && (selected || highlighted))
				{
					minimum_color = global_real_argb_orange;
					maximum_color = global_real_argb_red;
				}
				else if (TEST_BIT(editor_get_modifier_keys(), 2))
				{
					minimum_color = global_real_argb_lightblue;
					maximum_color = global_real_argb_blue;
				}
				break;
		}

		render_debug_sound_at_point(
			sound_scenery->sound_scenery.volume_type,
			&sound_scenery->object.position,
			&orientation.forward,
			sound_scenery->sound_scenery.height,
			minimum_distance,
			maximum_distance,
			inner_cone_angle,
			outer_cone_angle,
			minimum_color,
			maximum_color);
	}
}

unsigned long c_scenario_sound_scenery_picker::get_active_picker_flags() const
{
	return TEST_BIT(editor_get_modifier_keys(), 2) ? FLAG(_picker_sound_scenery_height) : 0;
}

c_scenario_placement_object_picker::c_scenario_placement_object_picker(scenario_object_collection &collection) :
	m_collection(collection)
{
	set_picker(_picker_object_scale, new c_scenario_object_scale_picker, new c_scenario_object_scale_move_task(&collection));
}

unsigned long c_scenario_placement_object_picker::get_active_picker_flags() const
{
	return TEST_BIT(editor_get_modifier_keys(), 2) ? FLAG(_picker_object_scale) : 0;
}

bool c_scenario_placement_object_picker::get_render_sphere(long object_index, real_point3d *center, real *radius) const
{
	s_scenario_object const *scenario_object = (s_scenario_object const *)m_collection.get_block()->get_element(object_index);
	object_definition const *definition = scenario_object_get_object_definition(global_scenario_get(), scenario_object);

	if (definition)
	{
		*center = scenario_object->object.position;
		*radius = scenario_object_get_scale(scenario_object) * definition->object.bounding_radius;
	}

	return definition != NULL;
}

void c_scenario_placement_object_picker::render_object(long object_index, real_point3d const &camera_position, long selected_type, bool selected, bool highlighted) const
{
	s_scenario_object const *scenario_object = (s_scenario_object const *)m_collection.get_block()->get_element(object_index);
	object_definition const *definition = scenario_object_get_object_definition(global_scenario_get(), scenario_object);

	if (definition)
	{
		real_argb_color const *color = selected || highlighted ? global_real_argb_red : global_real_argb_darkgreen;

		if (((selected || highlighted) && selected_type != NONE) || get_active_picker_flags())
		{
			real_point3d center;

			if (scenario_object_get_bounding_center(global_scenario_get(), scenario_object, &center))
			{
				render_debug_sphere(false, &center, scenario_object_get_scale(scenario_object) * definition->object.bounding_radius, color);
			}
		}
	}
}

bool c_sound_scenery_height_picker::hit_test(s_picker_object_reference const &object, s_picker_ray const &ray, long type, real_point3d *hit_point)
{
	bool hit = false;

	if (TEST_BIT(editor_get_modifier_keys(), 2))
	{
		tag_block_interface *block = object.collection->get_block();

		if (block)
		{
			s_scenario_sound_scenery const *sound_scenery = (s_scenario_sound_scenery const *)block->get_element(object.object_index);
			sound_scenery_definition const *definition = (sound_scenery_definition const *)scenario_object_get_object_definition(global_scenario_get(), (s_scenario_object const *)sound_scenery);

			if (sound_scenery->sound_scenery.volume_type == _sound_volume_cylinder && definition)
			{
				real_point3d center = sound_scenery->object.position;
				real_plane3d plane;
				real_point3d point;

				center.z += sound_scenery->sound_scenery.height;
				plane.n = *global_up3d;
				plane.d = dot_product3d((real_vector3d const *)&center, &plane.n);

				real t = vector_intersect_plane3d(&ray.origin, &ray.direction, &plane);

				hit = t <= 1.0f && point_in_circle((real_point2d const *)point_from_line3d(&ray.origin, &ray.direction, t, &point), (real_point2d const *)&center, definition->sound_scenery.runtime_maximum_distance);

				if (hit)
				{
					*hit_point = point;
				}
			}
		}
	}

	return hit;
}

bool c_scenario_object_scale_picker::hit_test(s_picker_object_reference const &object, s_picker_ray const &ray, long type, real_point3d *hit_point)
{
	bool hit = false;
	s_scenario_object const *scenario_object = (s_scenario_object const *)object.collection->get_block()->get_element(object.object_index);
	object_definition const *definition = scenario_object_get_object_definition(global_scenario_get(), scenario_object);
	real_point3d center;

	if (definition && scenario_object_get_bounding_center(global_scenario_get(), scenario_object, &center))
	{
		real radius = scenario_object_get_scale(scenario_object) * definition->object.bounding_radius;
		real t = fast_vector_intersection_with_sphere(&ray.origin, &ray.direction, &center, radius);

		hit = PIN(t, 0.0f, 1.05f) == t;

		if (hit)
		{
			point_from_line3d(&ray.origin, &ray.direction, t, hit_point);
		}
	}

	return hit;
}

long c_scenario_object_picker_container_base::hit_test(long object_index, real_point3d const &origin, real_vector3d const &direction, real_point3d *hit_point, real *hit_distance) const
{
	s_picker_object_reference object;
	s_picker_ray ray;
	real_point3d picker_hit_point;

	object.collection = &get_collection();
	object.object_index = object_index;
	ray.origin = origin;

	long selection_type = NONE;

	ray.direction = direction;

	unsigned long active_picker_flags = get_active_picker_flags();

	for (long type = 0, picker_count = get_picker_count(); type < picker_count; type++)
	{
		if (TEST_BIT(active_picker_flags, type))
		{
			c_scenario_object_picker *picker = get_picker(type);

			if (picker && picker->hit_test(object, ray, type, &picker_hit_point))
			{
				update_selection_type(&selection_type, 0, type, origin, picker_hit_point, hit_distance);
			}
		}
	}

	if (selection_type != NONE)
	{
		*hit_point = picker_hit_point;
	}

	return selection_type;
}

create_tool_move_task *c_scenario_object_picker_container_base::get_move_task(long type) const
{
	return get_picker_move_task(type);
}

bool c_scenario_object_picker_container_base::is_valid_selection_type(long type) const
{
	return type >= 0 && type < get_picker_count();
}

long c_scenario_object_picker_container_base::get_picker_count() const
{
	return m_pickers.size();
}

long c_scenario_object_picker_container_base::get_move_task_count() const
{
	return m_move_tasks.size();
}

bool c_scenario_object_picker_container_base::initialize_object(long object_index, editor_collision_result const &collision) const
{
	return true;
}

c_scenario_object_picker *c_scenario_object_picker_container_base::get_picker(long type) const
{
	return m_pickers.at(type).get();
}

create_tool_move_task *c_scenario_object_picker_container_base::get_picker_move_task(long type) const
{
	return m_move_tasks.at(type).get();
}

void c_scenario_object_picker_container_base::set_picker(unsigned long type, c_scenario_object_picker *picker, create_tool_move_task *move_task)
{
	if ((long)type >= get_picker_count())
	{
		m_pickers.resize(type + 1);
	}

	if ((long)type >= get_move_task_count())
	{
		m_move_tasks.resize(type + 1);
	}

	m_pickers.at(type).reset(picker);
	m_move_tasks.at(type).reset(move_task);
}

c_spawn_area_picker::c_spawn_area_picker(scenario_object_collection &collection) :
	m_collection(collection)
{
	set_picker(
		_picker_upper_height,
		new c_spawn_area_height_picker(true, &s_static_spawn_zone::upper_height, &s_static_spawn_zone::lower_height),
		new c_spawn_area_height_move_task(&collection, true, &s_static_spawn_zone::upper_height, &s_static_spawn_zone::lower_height));
	set_picker(
		_picker_lower_height,
		new c_spawn_area_height_picker(false, &s_static_spawn_zone::lower_height, &s_static_spawn_zone::upper_height),
		new c_spawn_area_height_move_task(&collection, false, &s_static_spawn_zone::lower_height, &s_static_spawn_zone::upper_height));
	set_picker(
		_picker_inner_radius,
		new c_spawn_area_radius_picker(&s_static_spawn_zone::inner_radius),
		new c_spawn_area_radius_move_task(&collection, false, &s_static_spawn_zone::inner_radius, &s_static_spawn_zone::outer_radius));
	set_picker(
		_picker_outer_radius,
		new c_spawn_area_radius_picker(&s_static_spawn_zone::outer_radius),
		new c_spawn_area_radius_move_task(&collection, true, &s_static_spawn_zone::outer_radius, &s_static_spawn_zone::inner_radius));
}

unsigned long c_spawn_area_picker::get_active_picker_flags() const
{
	return (TEST_BIT(editor_get_modifier_keys(), 2) ? FLAG(_picker_lower_height) | FLAG(_picker_upper_height) : 0) |
		(TEST_BIT(editor_get_modifier_keys(), 0) ? FLAG(_picker_inner_radius) | FLAG(_picker_outer_radius) : 0);
}

bool c_spawn_area_picker::initialize_object(long object_index, editor_collision_result const &collision) const
{
	s_static_spawn_zone *zone = (s_static_spawn_zone *)m_collection.get_block()->get_element(object_index);

	if (fabs(zone->outer_radius) < _real_epsilon)
	{
		zone->outer_radius = 1.0f;
	}

	if (fabs(zone->inner_radius) < _real_epsilon)
	{
		zone->inner_radius = zone->outer_radius * 0.5f;
	}

	return true;
}

bool c_spawn_area_picker::get_render_sphere(long object_index, real_point3d *center, real *radius) const
{
	return false;
}

void c_spawn_area_picker::render_object(long object_index, real_point3d const &camera_position, long selected_type, bool selected, bool highlighted) const
{
	s_static_spawn_zone const *zone = (s_static_spawn_zone const *)m_collection.get_block()->get_element(object_index);
	real_point3d base;
	real_vector3d height;

	point_from_line3d(&zone->position, global_up3d, zone->lower_height, &base);
	scale_vector3d(global_up3d, MAX(zone->upper_height - zone->lower_height, MINIMUM_SPAWN_AREA_SIZE), &height);
	render_debug_cylinder(false, &base, &height, zone->outer_radius, selected_type == _picker_outer_radius && (selected || highlighted) ? global_real_argb_cyan : global_real_argb_darkgreen);

	if (selected_type == _picker_lower_height && (selected || highlighted))
	{
		real_plane3d plane;

		plane3d_from_point_and_normal(&plane, global_origin3d, global_up3d);
		render_debug_circle(false, &plane, _z, true, (real_point2d const *)&base, zone->outer_radius, global_real_argb_red, zone->position.z + zone->lower_height);
	}
	else if (selected_type == _picker_upper_height && (selected || highlighted))
	{
		real_plane3d plane;

		plane3d_from_point_and_normal(&plane, global_origin3d, global_up3d);
		render_debug_circle(false, &plane, _z, true, (real_point2d const *)&base, zone->outer_radius, global_real_argb_red, zone->position.z + zone->upper_height);
	}

	render_debug_cylinder(false, &base, &height, zone->inner_radius, selected_type == _picker_inner_radius && (selected || highlighted) ? global_real_argb_cyan :
		TEST_BIT(editor_get_modifier_keys(), 0) ? global_real_argb_blue : global_real_argb_black);
}

bool c_spawn_area_height_picker::hit_test(s_picker_object_reference const &object, s_picker_ray const &ray, long type, real_point3d *hit_point)
{
	bool hit = false;

	tag_block_interface *block = object.collection->get_block();

	if (block)
	{
		s_static_spawn_zone const *zone = (s_static_spawn_zone const *)block->get_element(object.object_index);

		if (zone && zone->outer_radius > 0.0f)
		{
			real_point3d center = zone->position;
			real_plane3d plane;
			real_point3d point;

			/* the two planes never coincide, so that both can be picked */
			center.z += m_upper ?
				FLOOR(zone->*m_limit + MINIMUM_SPAWN_AREA_SIZE, zone->*m_height) :
				MIN(zone->*m_height, zone->*m_limit - MINIMUM_SPAWN_AREA_SIZE);
			plane.n = *global_up3d;
				plane.d = dot_product3d((real_vector3d const *)&center, &plane.n);

			real t = vector_intersect_plane3d(&ray.origin, &ray.direction, &plane);

			hit = t <= 1.0f && point_in_circle((real_point2d const *)point_from_line3d(&ray.origin, &ray.direction, t, &point), (real_point2d const *)&center, zone->outer_radius);

			if (hit)
			{
				*hit_point = point;
			}
		}
	}

	return hit;
}

bool c_spawn_area_radius_picker::hit_test(s_picker_object_reference const &object, s_picker_ray const &ray, long type, real_point3d *hit_point)
{
	bool hit = false;
	tag_block_interface *block = object.collection->get_block();

	if (block)
	{
		s_static_spawn_zone const *zone = (s_static_spawn_zone const *)block->get_element(object.object_index);
		real_point3d base = zone->position;

		base.z += zone->lower_height;

		if (zone->upper_height - zone->lower_height >= MINIMUM_SPAWN_AREA_SIZE)
		{
			real t = 0.0f;
			real_vector3d normal;

			hit = pill_test_vector3d(&base, zone->upper_height - zone->lower_height, MAX(MINIMUM_SPAWN_AREA_SIZE, zone->*m_radius), &ray.origin, &ray.direction, &t, &normal);

			if (hit)
			{
				/* the far side of the cylinder, when the ray leaves it again */
				real_point3d inside_point;
				real far_t = t;

				point_from_line3d(&ray.origin, &ray.direction, (t + MINIMUM_SPAWN_AREA_SIZE), &inside_point);

				if (pill_test_vector3d(&base, zone->upper_height - zone->lower_height, MAX(MINIMUM_SPAWN_AREA_SIZE, zone->*m_radius), &inside_point, &ray.direction, &far_t, &normal))
				{
					point_from_line3d(&ray.origin, &ray.direction, far_t, hit_point);
				}
				else
				{
					point_from_line3d(&ray.origin, &ray.direction, t, hit_point);
				}
			}
		}
		else
		{
			real_point3d center = zone->position;
			real_plane3d plane;
			real_point3d point;

			center.z += zone->lower_height;
			plane3d_from_point_and_normal(&plane, &center, global_up3d);

			real t = vector_intersect_plane3d(&ray.origin, &ray.direction, &plane);

			if (t <= 1.0f)
			{
				point_from_line3d(&ray.origin, &ray.direction, t, &point);

				if (point_in_circle((real_point2d const *)&point, (real_point2d const *)&center, MAX(MINIMUM_SPAWN_AREA_SIZE, zone->*m_radius)))
				{
					*hit_point = point;
					hit = true;
				}
			}
		}
	}

	return hit;
}

void c_sound_scenery_height_move_task::initialize(create_tool_interface *tool, point2d const &screen_point)
{
	tag_block_interface *block = m_collection->get_block();
	s_scenario_sound_scenery const *focus_sound_scenery = (s_scenario_sound_scenery const *)block->get_element(tool->get_focus_index());
	real_point3d origin;
	real_vector3d direction;
	real_plane3d plane;
	real_point3d point;

	global_game_view->inverse_transform_screen_point(screen_point, &origin, &direction);
	plane.n = *global_up3d;
	plane.d = focus_sound_scenery->object.position.z + focus_sound_scenery->sound_scenery.height;
	point_from_line3d(&origin, &direction, vector_intersect_plane3d(&origin, &direction, &plane), &point);
	m_translate_task.set_axis(*global_up3d);
	m_translate_task.set_position(point);
	m_translate_task.initialize(screen_point);
	m_offset = 0.0f;

	bit_vector const &selected_items = tool->get_selected_items();

	m_initial_heights.resize(selected_items.set_flag_count());

	for (long index = selected_items.first_set_flag(), selected_index = 0; index != NONE; index = selected_items.next_set_flag(index), selected_index++)
	{
		s_scenario_sound_scenery const *sound_scenery = (s_scenario_sound_scenery const *)block->get_element(index);

		m_initial_heights.element(selected_index) = sound_scenery->sound_scenery.height;
	}
}

void c_sound_scenery_height_move_task::move_to(create_tool_interface *tool, point2d const &screen_point)
{
	m_translate_task.move_to(screen_point);
	m_offset += m_translate_task.get_offset();

	bit_vector const &selected_items = tool->get_selected_items();
	tag_block_interface *block = m_collection->get_block();
	for (long index = selected_items.first_set_flag(), selected_index = 0; index != NONE; index = selected_items.next_set_flag(index), selected_index++)
	{
		s_scenario_sound_scenery *sound_scenery = (s_scenario_sound_scenery *)block->get_element(index);

		sound_scenery->sound_scenery.height = FLOOR(m_initial_heights.element(selected_index) + m_offset, 0.0f);
	}
}

real c_scenario_object_scale_move_task::get_distance_from_center(create_tool_interface *tool, point2d const &screen_point) const
{
	s_scenario_object const *focus_object = (s_scenario_object const *)m_collection->get_block()->get_element(tool->get_focus_index());
	real_point3d origin;
	real_vector3d direction;
	real_point3d center;

	global_game_view->inverse_transform_screen_point(screen_point, &origin, &direction);
	scenario_object_get_bounding_center(global_scenario_get(), focus_object, &center);

	return square_root(point_to_line_distance_squared3d(&center, &origin, &direction));
}

void c_scenario_object_scale_move_task::initialize(create_tool_interface *tool, point2d const &screen_point)
{
	m_initial_distance = get_distance_from_center(tool, screen_point);
	m_initial_distance = MAX(m_initial_distance, MINIMUM_OBJECT_SCALE);

	tag_block_interface *block = m_collection->get_block();
	bit_vector const &selected_items = tool->get_selected_items();

	m_initial_scales.resize(selected_items.set_flag_count());

	for (long index = selected_items.first_set_flag(), selected_index = 0; index != NONE; index = selected_items.next_set_flag(index), selected_index++)
	{
		s_scenario_object const *scenario_object = (s_scenario_object const *)block->get_element(index);

		m_initial_scales.element(selected_index) = scenario_object_get_scale(scenario_object);
	}
}

void c_scenario_object_scale_move_task::move_to(create_tool_interface *tool, point2d const &screen_point)
{
	real scale = get_distance_from_center(tool, screen_point) / m_initial_distance;
	bit_vector const &selected_items = tool->get_selected_items();
	tag_block_interface *block = m_collection->get_block();
	for (long index = selected_items.first_set_flag(), selected_index = 0; index != NONE; index = selected_items.next_set_flag(index), selected_index++)
	{
		s_scenario_object *scenario_object = (s_scenario_object *)block->get_element(index);

		scenario_object->object.scale = FLOOR(scale * m_initial_scales.element(selected_index), MINIMUM_OBJECT_SCALE);
	}
}

void c_spawn_area_height_move_task::initialize(create_tool_interface *tool, point2d const &screen_point)
{
	tag_block_interface *block = m_collection->get_block();
	s_static_spawn_zone const *focus_zone = (s_static_spawn_zone const *)block->get_element(tool->get_focus_index());
	real_point3d origin;
	real_vector3d direction;
	real_plane3d plane;
	real_point3d point;

	global_game_view->inverse_transform_screen_point(screen_point, &origin, &direction);
	plane.n = *global_up3d;
	plane.d = focus_zone->position.z + focus_zone->*m_height;
	point_from_line3d(&origin, &direction, vector_intersect_plane3d(&origin, &direction, &plane), &point);
	m_translate_task.set_axis(*global_up3d);
	m_translate_task.set_position(point);
	m_translate_task.initialize(screen_point);
	m_offset = 0.0f;

	bit_vector const &selected_items = tool->get_selected_items();

	m_initial_heights.resize(selected_items.set_flag_count());

	for (long index = selected_items.first_set_flag(), selected_index = 0; index != NONE; index = selected_items.next_set_flag(index), selected_index++)
	{
		s_static_spawn_zone const *zone = (s_static_spawn_zone const *)block->get_element(index);

		m_initial_heights.element(selected_index) = zone->*m_height;
	}
}

void c_spawn_area_height_move_task::move_to(create_tool_interface *tool, point2d const &screen_point)
{
	m_translate_task.move_to(screen_point);
	m_offset += m_translate_task.get_offset();

	bit_vector const &selected_items = tool->get_selected_items();
	tag_block_interface *block = m_collection->get_block();
	for (long index = selected_items.first_set_flag(), selected_index = 0; index != NONE; index = selected_items.next_set_flag(index), selected_index++)
	{
		s_static_spawn_zone *zone = (s_static_spawn_zone *)block->get_element(index);

		zone->*m_height = m_upper ?
			MAX(zone->*m_limit, m_initial_heights.element(selected_index) + m_offset) :
			MIN(zone->*m_limit, m_initial_heights.element(selected_index) + m_offset);
	}
}

real_vector3d *c_spawn_area_radius_move_task::get_vector_to_center(create_tool_interface *tool, point2d const &screen_point, real_vector3d *vector) const
{
	real_point3d origin;
	real_vector3d direction;
	real_point3d point;

	global_game_view->inverse_transform_screen_point(screen_point, &origin, &direction);
	point_from_line3d(&origin, &direction, vector_intersect_plane3d(&origin, &direction, &m_plane), &point);

	return vector_from_points3d(&point, &m_center, vector);
}

void c_spawn_area_radius_move_task::initialize(create_tool_interface *tool, point2d const &screen_point)
{
	tag_block_interface *block = m_collection->get_block();
	s_static_spawn_zone const *focus_zone = (s_static_spawn_zone const *)block->get_element(tool->get_focus_index());

	m_plane.n = *global_up3d;
	m_plane.d = focus_zone->position.z + focus_zone->lower_height;
	m_center = focus_zone->position;
	m_center.z += focus_zone->lower_height;
	get_vector_to_center(tool, screen_point, &m_initial_vector);

	/* the scale of the radius is the dot product with this vector */
	scale_vector3d(&m_initial_vector, 1.0f / MAX(magnitude_squared3d(&m_initial_vector), MINIMUM_SPAWN_AREA_SIZE), &m_initial_vector);

	bit_vector const &selected_items = tool->get_selected_items();

	m_initial_radii.resize(selected_items.set_flag_count());

	for (long index = selected_items.first_set_flag(), selected_index = 0; index != NONE; index = selected_items.next_set_flag(index), selected_index++)
	{
		s_static_spawn_zone const *zone = (s_static_spawn_zone const *)block->get_element(index);

		m_initial_radii.element(selected_index) = zone->*m_radius;
	}
}

void c_spawn_area_radius_move_task::move_to(create_tool_interface *tool, point2d const &screen_point)
{
	real_vector3d vector;

	get_vector_to_center(tool, screen_point, &vector);

	real scale = dot_product3d(&vector, &m_initial_vector);

	scale = MAX(scale, 0.0f);

	bit_vector const &selected_items = tool->get_selected_items();
	tag_block_interface *block = m_collection->get_block();
	for (long index = selected_items.first_set_flag(), selected_index = 0; index != NONE; index = selected_items.next_set_flag(index), selected_index++)
	{
		s_static_spawn_zone *zone = (s_static_spawn_zone *)block->get_element(index);

		zone->*m_radius = m_outer ?
			MAX(zone->*m_limit, scale * m_initial_radii.element(selected_index)) :
			MIN(zone->*m_limit, scale * m_initial_radii.element(selected_index));
	}
}
