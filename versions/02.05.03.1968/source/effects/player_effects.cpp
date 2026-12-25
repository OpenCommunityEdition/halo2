/* ---------- headers */

#include "cseries/cseries.h"
#include "effects/player_effects.h"
#include "game/player_rumble.h"
#include "game/players.h"
#include "math/periodic_functions.h"
#include "math/real_math.h"
#include "objects/damage_effect_definitions.h"

/* ---------- types */

struct continuous_player_effect_datum
{
	real rumble_frequencies[NUMBER_OF_RUMBLE_FREQUENCIES];
	real translational_shake;
	real rotational_shake;
};

struct player_effect_datum
{
	real_vector3d direction;
	real_vector3d jitter;
	screen_flash_definition screen_flash;
	camera_impulse_definition camera_impulse;
	camera_shake_definition camera_shake;
	continuous_player_effect_datum continuous_effect;
	short continuous_effect_timer;
	short screen_flash_time_left;
	short camera_impulse_time_left;
	short camera_shake_time_left;
	byte damage_indicator_ticks[NUMBER_OF_DAMAGE_INDICATOR_DIRECTIONS];
	byte flags;
	byte damage_ticks;
	real_vector3d damage_direction_in_viewspace;
	real camera_shake_scale;
	real camera_impulse_scale;
};

struct screen_fade_definition
{
	real_rgb_color color;
	long start_time;
	short ticks;
	bool fading_out;
};

struct scripted_player_effect_definition
{
	real_point3d max_translation;
	real_euler_angles3d max_rotation;
	real max_intensity;
	short timer;
	short total_time;
};

struct player_effect_globals_definition
{
	screen_fade_definition screen_fade;
	scripted_player_effect_definition scripted_effect;
	unsigned long global_flags;
	long reference_time;
	player_effect_datum player_effects[k_number_of_users];
};

/* ---------- prototypes */

real effect_scale_value(short transition, real scale, real dt, real duration);

/* ---------- globals */

static player_effect_globals_definition *player_effect_globals;

/* ---------- code */

void player_effect_dispose(void)
{
}

void player_effect_dispose_from_old_map(void)
{
}

void scripted_player_effect_set_translation(real x, real y, real z)
{
	set_real_point3d(&player_effect_globals->scripted_effect.max_translation, x, y, z);
}

void scripted_player_effect_set_rumble(real left_frequency, real right_frequency)
{
	rumble_player_set_scripted_values(left_frequency, right_frequency);
}

real effect_scale_value(short transition, real scale, real dt, real duration) // static, but nothing calls it yet
{
	real value = transition_function_evaluate(transition, 1.0f - dt / duration) * scale;

	return value;
}
