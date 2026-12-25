#ifndef __POINT_PHYSICS_H__
#define __POINT_PHYSICS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "scenario/scenario.h"
#include "tag_files/tag_group_tags.h"

/* ---------- macros */

#define point_physics_definition_get(index) ((point_physics_definition *)tag_get(POINT_PHYSICS_DEFINITION_TAG, index))

/* ---------- forward declarations */

struct s_global_material_index;
struct point_physics_definition;

/* ---------- prototypes */

unsigned long point_physics_update(long flags, point_physics_definition const *definition, location *location, short force_weather_palette_index, real_point3d *position, real_vector3d *translational_velocity, real_vector3d const *translational_force, real_vector3d *collision_normal, s_global_material_index *collision_global_material_type, real radius, real dt);
void point_physics_initialize(void);
void point_physics_dispose(void);
void point_physics_initialize_for_new_map(void);
void point_physics_dispose_from_old_map(void);

/* ---------- globals */

extern bool debug_point_physics;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

real point_physics_definition_get_mass(point_physics_definition *definition, real radius);
point_physics_definition *point_physics_definition_interpolate(point_physics_definition const *physics1, point_physics_definition const *physics2, real t, point_physics_definition *result);

#endif // __POINT_PHYSICS_H__
