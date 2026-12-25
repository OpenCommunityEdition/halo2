/* ---------- headers */

#include "cseries/cseries.h"
#include "game/aim_assist.h"
#include "game/player_control.h"
#include "game/players.h"
#include "math/real_math.h"
#include "units/units.h"

/* ---------- types */

struct player_control
{
	long unit_index;
	unsigned long control_flags;
	word action_flags;
	word pad;
	word inhibited_button_bit_vector;
	word reset_button_when_released_bit_vector;
	real_euler_angles2d desired_angles;
	real_vector2d throttle;
	real primary_trigger;
	real secondary_trigger;
	s_unit_weapon_set desired_weapon_set;
	short desired_grenade_index;
	short desired_zoom_level;
	bool use_autolevel;
	char autolevel_ticks;
	real_vector3d last_local_physics_forward;
	long last_local_physics_object_index;
	s_aim_assist_targeting_result aim_assist_targeting;
	bool magnetism_active;
	s_player_action_context action_context;
	real look_yaw_acceleration_time;
	real look_pitch_acceleration_time;
	real pitch_minimum;
	real pitch_maximum;
	bool crouching;
	bool tracking_temporary_zoom;
	short saved_zoom_level;
	short tracking_temporary_zoom_ticks;
	bool rotate_weapons_in_progress;
	bool rotate_weapons_suppress;
	bool secondary_trigger_suppress;                 /* until the button that fired the second weapon is released */
	bool weapon_is_lowered;
	bool lower_weapon_button_was_down;
};

/* ---------- prototypes */

player_control *player_control_get(long user_index); // static, not matched yet

/* ---------- code */

void player_control_dispose(void)
{
}

void player_control_dispose_from_old_map(void)
{
}

real_euler_angles2d const *player_control_get_facing_angles(long output_user_index);

void player_control_get_aiming_vector(long output_user_index, real_vector3d *aiming_vector)
{
	long player_index = player_index_from_user_index(output_user_index);

	player_build_aiming_vector_from_facing(player_index, player_control_get_facing_angles(output_user_index), aiming_vector);
}

long player_control_get_aiming_unit_index(long output_user_index)
{
	player_control const *player_control = player_control_get(output_user_index);

	return unit_get_aiming_unit_index(player_control->unit_index);
}

void player_control_unzoom_all(void)
{
	for (long input_user_index = 0; input_user_index < k_number_of_users; input_user_index++)
	{
		player_control_unzoom(input_user_index);
	}
}

void player_control_unzoom(long input_user_index);
