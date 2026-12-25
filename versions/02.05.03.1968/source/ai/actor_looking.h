#ifndef __ACTOR_LOOKING_H__
#define __ACTOR_LOOKING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

struct direction_specification;
union real_point3d;
union real_vector3d;

/* ---------- prototypes */

void actor_look_affect_movement(long actor_index);
real actor_look_compute_prop_interest(long actor_index, long prop_ref_index);
bool actor_look_decode_direction(long actor_index, direction_specification *specification, real_vector3d *direction);
void actor_looking_test_validity(long actor_index, real_vector3d *direction, bool *valid_aim, bool *valid_look);
bool actor_get_looking_bounds(long actor_index, real *look_yaw_deviation, real *aim_yaw_deviation, real *look_aim_delta_left, real *look_aim_delta_right);
void reset_idle_timers(long actor_index);
void advance_idle_timers(long actor_index);
bool find_new_random_vector(long actor_index, bool major, bool aiming, direction_specification *direction);
void actor_look_update(long actor_index);
bool aiming_at_target(long actor_index);
bool looking_at_target(long actor_index);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

bool actor_look_secondary(long actor_index, short type, short priority, direction_specification *direction);
void actor_look_secondary_stop(long actor_index);
real idle_time_get(long actor_index, bool major, bool aiming);
bool generate_idle_vector(long actor_index, bool generate_minor_axis, bool aiming, real_vector3d *result_vector);

#endif // __ACTOR_LOOKING_H__
