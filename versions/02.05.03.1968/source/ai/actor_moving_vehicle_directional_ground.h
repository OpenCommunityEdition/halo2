#ifndef __ACTOR_MOVING_VEHICLE_DIRECTIONAL_GROUND_H__
#define __ACTOR_MOVING_VEHICLE_DIRECTIONAL_GROUND_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- forward declarations */

struct character_vehicle_properties;
struct obstacles;
struct turn_info;
struct unit_datum;

/* ---------- prototypes */

union real_vector3d;

void actor_move_calculate_directional_ground_movement(long, real_vector3d const *, real_vector3d *, short *, real_vector3d *, bool *, bool *);
void debug_warthog_turn_info(long actor_index);

/* ---------- globals */

extern real_point3d ideal_round_aim_point;
extern real_point3d round_aim_point;
extern real_point3d round_turn_center;
extern real_point3d round_turn_collision_point;
extern bool round_turn_collision_valid;
extern real round_turn_radius;
extern bool valid_ideal_round_turn;
extern bool valid_round_turn;
extern real debug_throttle_desired_speed;
extern real debug_throttle_direction_attenuation;
extern real debug_throttle_goal_attenuation;
extern real debug_throttle_turn_attenuation;

#endif // __ACTOR_MOVING_VEHICLE_DIRECTIONAL_GROUND_H__
