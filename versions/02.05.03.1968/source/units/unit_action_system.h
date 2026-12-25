#ifndef __UNIT_ACTION_SYSTEM_H__
#define __UNIT_ACTION_SYSTEM_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "memory/static_arrays.h"

/* ---------- constants */

enum e_unit_action
{
	_unit_action_none = NONE,
	_unit_action_grenade = 0,
	_unit_action_vehicle_enter,
	_unit_action_vehicle_exit,
	_unit_action_vehicle_exit_immediate,
	_unit_action_weapon_primary_reload = 10,
	_unit_action_weapon_secondary_reload,
	_unit_action_weapon_switch = 15,
	_unit_action_weapon_drop,
	_unit_action_ai_impulse = 19,
	k_unit_action_count
};

/* s_unit_action_state.flags */
enum
{
	_unit_action_vehicle_exit_to_standing_bit = 0,
	_unit_action_vehicle_ejection_kill_bit,
	k_unit_action_flags_count
};

/* s_unit_action_state.throw_state */
enum
{
	_throw_idle = 0,
	_throw_wind_up,
	_throw_in_hand,
	_throw_ending,
	k_throw_state_count
};

enum e_unit_posture
{
	_unit_posture_none = 0,
	_unit_posture_climb,
	_unit_posture_vault,
	_unit_posture_takeoff,
	_unit_posture_land,
	_unit_posture_perch,
	_unit_posture_wall_lean,
	_unit_posture_wall_lean_open,
	k_unit_posture_count
};

enum
{
	_ai_impulse_interpolation_none = 0,
	_ai_impulse_interpolation_short,
	_ai_impulse_interpolation_long,
	k_ai_impulse_interpolation_count
};

enum
{
	_action_corner_none = 0,
	_action_corner_left,
	_action_corner_right,
	_action_bunker,
	k_action_corner_type_count
};

enum
{
	_action_smash_forward = 0,
	_action_smash_left,
	_action_smash_right,
	k_action_smash_direction_count
};

enum
{
	_perch_action_perch_left = 0,
	_perch_action_perch_right,
	_perch_action_perch_center,
	_perch_action_perch_ceiling,
	k_action_perch_direction_count
};

enum
{
	_unit_melee_direction_front = 0,
	_unit_melee_direction_back,
	_unit_melee_direction_offhand,
	_unit_melee_direction_tackle,
	k_unit_melee_direction_count
};

enum
{
	_unit_melee_player_type_none = 0,
	_unit_melee_player_type_strike,
	_unit_melee_player_type_dash,
	k_unit_melee_player_type_count
};

/* unit_action_request.resurrect.type */
enum
{
	_unit_resurrect_front = 0,
	_unit_resurrect_back,
	k_unit_resurrect_type_count
};

/* ---------- forward declarations */

enum e_unit_weapon_config;
enum string_id;
enum e_unit_messages;
struct s_unit_action_player_melee_strike;

/* ---------- types */

struct unit_action_request
{
	short type;                                      /* e_unit_action */
	union
	{
		struct
		{
			long vehicle_index;
			short seat_index;
		} vehicle_enter;
		struct
		{
			long impulse;
			bool valid_alignment;
			real_vector2d alignment;
		} ai_impulse;
	};
};

/* What the actions of a unit keep in it. */
struct s_unit_action_state
{
	unsigned long executing_actions[1];
	char throw_state;
	byte throw_ticks;
	short throw_full_power_ticks;
	long throw_object_index;
	long unknown_0c;
};

/* ---------- prototypes */

bool unit_action_update(long unit_index);
bool unit_action_submit(long unit_index, short action_type);
bool unit_action_submit(long unit_index, unit_action_request &request);
void unit_action_finished(long unit_index, short action_type);
void unit_action_interrupted(long unit_index, short action_type);
bool unit_action_executing(long unit_index, short action_type);
bool unit_action_weapon_switch_update(long);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_vector2d;

bool unit_action_exit_seat(long unit_index);
bool grenade_update(long);
void grenade_interrupt(long);
bool unit_action_ai_impulse(long, long, real_vector2d *);
bool unit_action_test_impulse(long, long);
bool unit_action_submit_impulse(long, long, real_vector2d *);

#endif // __UNIT_ACTION_SYSTEM_H__
