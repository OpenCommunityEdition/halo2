#ifndef __PHYSICS_H__
#define __PHYSICS_H__
#pragma once

/* ---------- types */

struct collision_feature_list;
struct mass_point_datum;
struct physics_instance;
struct physics_test_vector_result;
struct powered_mass_point_datum;
union real_point3d;
union real_vector3d;
struct s_material_physics_definition;

/* ---------- prototypes/PHYSICS.CPP */

void physics_set_gravity_absolute(real);
void physics_set_gravity_earth_relative(real);
bool physics_instance_new(physics_instance *instance, long object_index);
bool physics_test_point(physics_instance const *instance, real_point3d const *point);
bool physics_test_vector(physics_instance const *instance, real_point3d const *point, real_vector3d const *vector, physics_test_vector_result *result);
bool physics_get_features_in_sphere(physics_instance const *instance, real_point3d const *center, real radius, real height, real width, collision_feature_list *features);
void physics_update(long object_index, powered_mass_point_datum *powered_mass_points, mass_point_datum *mass_points, real_vector3d const *magic_force, real_vector3d const *magic_torque);
void physics_compute_new(physics_instance const *instance, powered_mass_point_datum const *powered_mass_points, mass_point_datum *mass_points, real_vector3d *total_force, real_vector3d *total_torque);
s_material_physics_definition *material_physics_get(long);
real pin_fraction(real value, real value0, real value1);
void physics_update_new(physics_instance const *instance, powered_mass_point_datum const *powered_mass_points, mass_point_datum const *mass_points, real_vector3d const *total_force, real_vector3d const *total_torque);
void render_debug_physics(physics_instance const *instance);

#endif // __PHYSICS_H__
