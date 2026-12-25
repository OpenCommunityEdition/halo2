#ifndef __SCENERY_H__
#define __SCENERY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "objects/objects.h"

/* ---------- constants */

enum
{
	_scenery_self_animated_idle_bit = 0,
	_scenery_detached_from_physics_bit
};

enum
{
	_scenery_lightmapping_policy_per_vertex = 0,
	_scenery_lightmapping_policy_per_pixel,
	_scenery_lightmapping_policy_dynamic
};

/* ---------- forward declarations */

enum string_id;
struct object_placement_data;
struct real_matrix4x3;
struct s_scenario_scenery;

/* ---------- types */

struct _scenery_datum
{
	unsigned long flags;
	short pathfinding_object_index;
	short pathfinding_policy;
	long lightmap_object_index;
	long animation_relative_object_index;
};

struct scenery_datum
{
	long definition_index;
	_object_datum object;
	_scenery_datum scenery;
};

/* ---------- macros */

#define scenery_get(index) ((scenery_datum *)object_get_and_verify_type(index, _object_mask_scenery))

/* ---------- prototypes */

void scenery_place(long scenery_index, s_scenario_scenery *scenario_scenery);
bool scenery_new(long object_index);
void scenery_delete(long scenery_index);
bool scenery_update(long scenery_index);
void scenery_animation_start(long scenery_index, long animation_graph_index, char const *animation_name);
void scenery_animation_start_at_frame(long scenery_index, long animation_graph_index, char const *animation_name, short frame_index);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_vector3d;
struct scenario;

void scenery_initialize(void);
void scenery_initialize_for_new_map(void);
void scenery_dispose_from_old_map(void);
void scenery_dispose(void);
bool scenery_pathfindable(scenario *, s_scenario_scenery *);
void scenery_animation_idle(long);
short scenery_get_animation_time(long scenery_index);
void scenery_accelerate(long, real_vector3d const *);

#endif // __SCENERY_H__
