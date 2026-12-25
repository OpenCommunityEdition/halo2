#ifndef __HAVOK_H__
#define __HAVOK_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum
{
	_havok_debug_mode_none = 0,
	_havok_debug_mode_movie,
	_havok_debug_mode_network,

	k_havok_debug_mode_count
};

enum e_havok_reclaim_memory_level
{
	_havok_reclaim_memory_level_garbage = 0,
	_havok_reclaim_memory_level_crates,
	_havok_reclaim_memory_level_units,

	k_havok_reclaim_memory_level_count
};

/* ---------- macros */

#ifndef DEBUG
#define get_havok_constants() (&g_havok_constants)
#define havok_can_modify_state() true
#endif

/* ---------- forward declarations */

class hkCdBody;
class hkConstraint;
class hkEntity;
class hkMoppBvTreeShape;
class hkPhantom;
class hkRigidBody;
class hkShape;
class hkWorld;
enum e_havok_group;
struct real_matrix4x3;
union real_point3d;
union real_rectangle3d;
union real_vector3d;

/* ---------- types */

struct s_havok_constants
{
	s_havok_constants();

	real havok_collision_tolerance;
	long havok_environment_type;
	long havok_debug_mode;
	real havok_shape_radius;
	bool havok_jumping_beans;
	bool havok_weld_environment;
	bool havok_enable_back_stepping;
	bool havok_enable_sweep_shapes;
	bool havok_display_stats;
	real havok_back_step_penetration_depth;
	bool havok_render_impacts;
	bool havok_render_collision_damage;
	bool havok_play_impact_effects;
	bool havok_play_biped_impact_effects;
	bool havok_render_shape_properties;
	bool havok_cleanup_inactive_agents;
};

/* ---------- prototypes */

void havok_initialize();
void havok_dispose();
void havok_initialize_for_new_map();
void havok_dispose_from_old_map();
void havok_initialize_for_new_structure_bsp();
void havok_dispose_from_old_structure_bsp();
void havok_save_to_game_state(void);
void havok_load_from_game_state(void);
void havok_object_new(long object_index);
void havok_object_delete(long object_index);
void havok_update(real);
void havok_debug_render();
void havok_display_stats(bool error_output);
void havok_object_set_position(long, real_point3d const *, real_vector3d const *, real_vector3d const *);
void havok_object_set_velocities(long, real_vector3d const *, real_vector3d const *);

#ifdef DEBUG
s_havok_constants const *get_havok_constants();
bool havok_can_modify_state();
#endif

/* ---------- globals */

extern s_havok_constants g_havok_constants;
extern hkMoppBvTreeShape *g_breakable_surface_mopp_bv_tree;
extern hkWorld *g_havok_world;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct collision_model;
struct physics_definition;

// does not compile yet: void hkDeallocateChunk(char *data, int count, HK_MEMORY_CLASS memory_class);
// does not compile yet: void hkDeallocateChunk(long *data, int count, HK_MEMORY_CLASS memory_class);
// does not compile yet: void hkDeallocateChunk(hkRigidBody **data, int count, HK_MEMORY_CLASS memory_class);
void havok_physics_definition_new(physics_definition *);
void havok_physics_definition_delete(physics_definition *);
void havok_collision_model_new(collision_model *);
void havok_collision_model_delete(collision_model *);
void havok_object_update(long);
hkRigidBody *havok_object_get_entity(long);
void havok_object_connect_entity(long, hkRigidBody *);
hkRigidBody *havok_object_disconnect_entity(long);

#endif // __HAVOK_H__
