#ifndef __ACTOR_MOVING_H__
#define __ACTOR_MOVING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/firing_positions.h"
#include "math/real_math.h"

/* ---------- constants */

enum
{
	_actor_moving_round_turn_in = 0,
	_actor_moving_round_turn_average,
	_actor_moving_round_turn_out
};

/* ---------- forward declarations */

struct ai_point3d;
struct object_marker;
struct obstacles;
struct path_collision_result;
struct path_input;
struct path_result;
struct path_state;
struct special_movement;

/* ---------- prototypes */

union real_point2d;
union real_vector2d;

void actor_destination_update(long actor_index);
bool actor_test_destination(long actor_index);
void actor_move_update(long actor_index);
void actor_get_stopping_distances(long actor_index, real *current_stopping_distance_reference, real *maximum_stopping_distance_reference);
bool actor_move_halt(long actor_index);
bool actor_move_to_point(long actor_index, real_point3d *destination, long sector_index, long ignore_target_object_index, bool keep_moving);
bool actor_move_to_point(long actor_index, ai_point3d *destination, long sector_index, long ignore_target_object_index, bool keep_moving);
bool actor_fly_to_point(long actor_index, ai_point3d *destination, long ignore_target_object_index, bool keep_moving);
bool actor_move_to_firing_position(long actor_index, firing_position_ref fp_ref, path_state *cached_path_state, bool keep_moving);
bool actor_move_to_prop(long actor_index, long prop_ref_index, real distance, bool keep_moving);
bool actor_move_animation_busy(long actor_index);
bool actor_move_try_evasion_vector(long actor_index, real_vector2d *evasion_vector, real evade_distance, real maximum_ledge_height, bool *evasion_is_ledge_reference, path_collision_result *result);
bool actor_move_try_evasion_direction(long actor_index, real_vector2d *alignment_vector, real evade_distance, short *evade_direction_reference, real maximum_ledge_height, bool *evasion_is_ledge_reference, path_collision_result *result);
bool actor_aim_jump(long actor_index, long unit_index, bool leap, real jump_magnitude, real_vector3d *jump_velocity);
void actor_move_calculate_free(bool move_in_3d, real_vector3d const *movement_direction, real_vector3d const *facing_direction, real_vector3d *throttle);
bool actor_path_has_path(long actor_index);
void actor_path_clear(long actor_index);
bool actor_path_refresh(long actor_index, bool new_destination, path_state *cached_path_state);
void actor_path_input_new(long actor_index, path_input *input);
bool actor_moving_vehicle_test_destination(long, real_point3d *, real, bool *, bool *, real_vector3d *);
real actor_moving_vehicle_round_turn(long, short, real_point2d *, real_point2d *, real_vector2d *, obstacles *);
real actor_moving_vehicle_desired_speed(long, real_point2d const *, real_vector2d const *, real_vector2d const *, real_vector2d const *, real);

/* ---------- globals */

extern obstacles g_obstacles_cache;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct firing_position_ref;
union real_point3d;
union real_vector3d;

bool actor_move_halt_at_firing_position(long actor_index);
bool actor_move_force_stop(long actor_index);
void actor_move_calculate_movement(long, real_vector3d const *, real_vector3d *, short *, real_vector3d *, bool *, bool *);
void actor_move_calculate_controlled_by_aiming(long, bool, real_vector3d const *, real_vector3d const *, real_vector3d const *, real_vector3d *, short *);
bool actor_path_at_destination(long actor_index);
firing_position_ref actor_path_get_destination_firing_position_index(long actor_index);
bool actor_path_3d_available(long actor_index, real_point3d const *destination_point, real *avoidance_distance_reference);

#endif // __ACTOR_MOVING_H__
