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
	unsigned long control_flags;                     /* e_unit_control_flags */
	word inhibited_button_bit_vector;
	word reset_button_when_released_bit_vector;
	real_euler_angles2d desired_angles;
	real_vector2d throttle;
	real primary_trigger;
	short desired_weapon_index;
	short desired_grenade_index;
	short desired_zoom_level;
	bool use_autolevel;
	char autolevel_ticks;
	long target_object_index;
	real autoaim_level;
	real magnetism_level;
	real look_acceleration_time;
	real pitch_minimum;
	real pitch_maximum;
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
