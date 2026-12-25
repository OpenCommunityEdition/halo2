#ifndef __LIGHT_VOLUME_WRAPPER_H__
#define __LIGHT_VOLUME_WRAPPER_H__
#pragma once

/* ---------- headers */

#include "boost/shared_ptr.hpp"
#include "math/real_math.h"
#include "objects/light_definitions.h"
#include "scenario/scenario_lights.h"

/* ---------- constants */

/* The handles of a light volume. */
enum volume_pick_type
{
	_volume_pick_position = 0,
	_volume_pick_position_x,
	_volume_pick_position_y,
	_volume_pick_position_z,
	_volume_pick_rotate_x,
	_volume_pick_rotate_y,
	_volume_pick_rotate_z,
	_volume_pick_width,
	_volume_pick_height,
	_volume_pick_uniform_scale,
	_volume_pick_target_point,
	_volume_pick_target_point_x,
	_volume_pick_target_point_y,
	_volume_pick_target_point_z,
	_volume_pick_near_cutoff,
	_volume_pick_falloff_distance,
	_volume_pick_cutoff_distance,
	_volume_pick_projection,
	NUMBER_OF_VOLUME_PICK_TYPES
};

/* light_volume_editing_flags; the last six are commands */
enum
{
	_light_volume_lock_target_point_bit = 0,
	_light_volume_lock_falloff_scale_bit,
	_light_volume_lock_cutoff_relative_to_target_point_bit,
	_light_volume_snap_light_to_surface_normal_bit,
	_light_volume_render_bounding_sphere_bit,
	_light_volume_dont_render_gel_bit,
	_light_volume_render_projection_on_structure_bit,
	_light_volume_reset_target_point_bit,
	_light_volume_snap_direction_to_target_point_bit,
	_light_volume_reset_scale_bit,
	_light_volume_reset_projection_scale_bit,
	_light_volume_reset_falloff_and_cutoff_bit,
	_light_volume_set_definition_from_light_bit,
	NUMBER_OF_LIGHT_VOLUME_EDITING_FLAGS
};

/* ---------- types */

/* How the changes of one member of a light act on the others. */
class light_volume_editing_flags
{
public:
	virtual bool test_flag(int flag) const;
	virtual unsigned long update_selection_flags(unsigned long flags) const;
};

/* A value of a light that a handle changes. */
template<typename t_type>
class light_volume_attribute
{
public:
	virtual t_type get_value(s_scenario_light const &light) const = 0;
	virtual void set_value_custom_flags(s_scenario_light *light, t_type const &value, boost::shared_ptr<light_volume_editing_flags> flags) = 0;

	void set_value(s_scenario_light *light, t_type const &value);
};

/* A member of s_scenario_light. The address is the one that it has in a light at address 0. */
template<typename t_type>
class member_light_volume_attribute : public light_volume_attribute<t_type>
{
public:
	member_light_volume_attribute(t_type *member_offset) :
		offset(member_offset)
	{
	}

	virtual t_type get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, t_type const &value, boost::shared_ptr<light_volume_editing_flags> flags);

private:
	t_type *offset;
};

/* The way from the source or the target point to a handle that always looks equally far away. */
class light_volume_constant_offset : public light_volume_attribute<real_vector3d>
{
public:
	light_volume_constant_offset(volume_pick_type new_type, bool new_from_target) :
		type(new_type),
		from_target(new_from_target)
	{
	}

	virtual real_vector3d get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real_vector3d const &value, boost::shared_ptr<light_volume_editing_flags> flags);

private:
	volume_pick_type type;
	bool from_target;
};

/* The way from the center of the plane of a light to the middle of one of its sides. */
class light_volume_scale_offset : public light_volume_attribute<real_vector3d>
{
public:
	light_volume_scale_offset(volume_pick_type new_type) :
		type(new_type)
	{
	}

	virtual real_vector3d get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real_vector3d const &value, boost::shared_ptr<light_volume_editing_flags> flags);

private:
	volume_pick_type type;
};

/* The distance of the plane with the handles for width and height. */
class light_volume_scaling_plane : public light_volume_attribute<real>
{
public:
	virtual real get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

class light_datum_near_cutoff_editor : public light_volume_attribute<real>
{
public:
	virtual real get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

class light_datum_falloff_distance_editor : public light_volume_attribute<real>
{
public:
	virtual real get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

class light_datum_cutoff_distance_editor : public light_volume_attribute<real>
{
public:
	virtual real get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

class light_datum_projection_scaler : public light_volume_attribute<real>
{
public:
	virtual real get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

class light_datum_uniform_scaler : public light_volume_attribute<real>
{
public:
	virtual real get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

class light_datum_height_scaler : public light_volume_attribute<real>
{
public:
	virtual real get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

class light_datum_width_scaler : public light_volume_attribute<real>
{
public:
	virtual real get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

class light_volume_source_point_editor : public light_volume_attribute<real_point3d>
{
public:
	virtual real_point3d get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real_point3d const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

class light_volume_target_point_editor : public light_volume_attribute<real_point3d>
{
public:
	virtual real_point3d get_value(s_scenario_light const &light) const;
	virtual void set_value_custom_flags(s_scenario_light *light, real_point3d const &value, boost::shared_ptr<light_volume_editing_flags> flags);
};

/* Moves and turns a whole light. The target point and the distances follow as the flags say. */
class light_volume_datum_editor
{
public:
	light_volume_datum_editor();

	void set_light(long new_light_count, long new_light_index, s_scenario_light *new_light, boost::shared_ptr<light_volume_editing_flags> const &new_flags);
	void set_origin(real_point3d const &position, real_quaternion const &rotation);
	void rotate(real_vector3d const &axis, real angle);

private:
	void update_orientation(s_scenario_light *new_light, real_quaternion const &rotation, real_matrix4x3 *matrix) const;
	void update_target_point(s_scenario_light *new_light, real_matrix4x3 const &matrix, real_point3d *local_target_point) const;
	void update_cutoff_distance(s_scenario_light *new_light, real_point3d const &local_target_point) const;
	void update_falloff_start(s_scenario_light *new_light, real_point3d const &local_target_point) const;

	real_vector3d local_target_direction;
	real falloff_fraction;
	boost::shared_ptr<light_volume_editing_flags> flags;
	s_scenario_light original_light;
	s_scenario_light *light;
	long light_count;
	long light_index;
};

/* ---------- prototypes */

void light_get_local_transform(s_scenario_light const &light, real_matrix4x3 *transform);

real light_definition_get_aspect_ratio(light_definition const *definition);
real light_definition_get_default_width(light_definition const *definition);
real light_definition_get_default_height_scale(light_definition const *definition);
real light_definition_get_default_field_of_view(light_definition const *definition);
real light_definition_get_default_falloff(light_definition const *definition);
real light_definition_get_default_cutoff(light_definition const *definition);
real light_definition_get_sphere_radius(light_definition const *definition);

scenario_object_palette_entry *light_get_palette_entry(s_scenario_light const &light);
light_definition *light_get_definition(s_scenario_light const &light);
short light_get_type(s_scenario_light const &light);
real light_get_actual_value(s_scenario_light const &light, real const &value, real (*get_default_value)(light_definition const *definition), bool default_if_zero);
real light_get_near_width(s_scenario_light const &light, bool default_if_zero);
real light_get_horizontal_fov(s_scenario_light const &light, bool default_if_zero);
real light_get_falloff_distance(s_scenario_light const &light, bool default_if_zero);
real light_get_cutoff_distance(s_scenario_light const &light, bool default_if_zero);
real light_get_aspect_ratio(s_scenario_light const &light);
real light_get_projection_width(s_scenario_light const &light, real distance);
real_point3d light_get_target_point(s_scenario_light const &light);
void light_get_render_sphere(s_scenario_light const &light, real_point3d *center, real *radius);

bool valid_light_local_target_point(real_point3d const &point);
bool valid_light_target_point(s_scenario_light const &light);
void move_target_point_to_cutoff_plane(s_scenario_light *light);

/* ---------- globals */

extern unsigned long global_light_volume_editing_flags_value;

#endif // __LIGHT_VOLUME_WRAPPER_H__
