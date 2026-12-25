#ifndef __AIM_ASSIST_H__
#define __AIM_ASSIST_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"

/* ---------- constants */

/* s_aim_assist_targeting_result.flags */
enum e_aim_assist_targeting_result_flags
{
	_aim_assist_targeting_result_cached_bit = 0,
	_aim_assist_targeting_result_predicted_projectile_impact_position_valid_bit,
	k_number_of_aim_assist_targeting_result_flags
};

/* ---------- types */

union real_point3d;
union real_vector3d;
struct s_aim_assist_result;

struct aim_assist_parameters
{
	real autoaim_angle;
	real autoaim_distance;
	real magnetism_angle;
	real magnetism_distance;
	real deviation_angle;
	unsigned long flags;
	real secondary_autoaim_angle;
	real secondary_autoaim_distance;
	real lock_on_distance;
};

struct s_aim_assist_targeting_result
{
	long object_index;
	long model_target_index;
	long target_player_index;
	real_point3d aiming_point;
	short flags;
	real primary_autoaim_level;
	real secondary_autoaim_level;
};

struct s_aim_assist_control_result
{
	real_euler_angles2d target_angular_velocity;
	real magnetism_level;
};

/* ---------- prototypes */

long player_aim_projectile(long player_index, real_point3d const *position, real_vector3d *direction);
long player_aim_assist(long, real *, real *, s_aim_assist_result *);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

long player_aim_assist_find_targeted_player(long);
real compute_composite_attenuation(real angle, real maximum_angle, real distance, real maximum_distance);
real compute_attenuation(real variable, real maximum);

#endif // __AIM_ASSIST_H__
