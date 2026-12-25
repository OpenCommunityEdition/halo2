#ifndef __GAME_SOUND_H__
#define __GAME_SOUND_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "scenario/scenario.h"

/* ---------- constants */

enum e_sound_spatialization_mode
{
	_sound_spatialization_mode_none = 0,
	_sound_spatialization_mode_absolute,
	_sound_spatialization_mode_relative,
	NUMBER_OF_SOUND_SPATIALIZATION_MODES
};

enum e_game_looping_sound_state
{
	_game_looping_sound_starting = 0,
	_game_looping_sound_active,
	_game_looping_sound_deactivating,
	_game_looping_sound_inactive,
	k_number_of_game_looping_sound_states,

	k_game_looping_sound_active_flags = FLAG(_game_looping_sound_starting) | FLAG(_game_looping_sound_active)
};

/* ---------- types */

struct sound_location
{
	real_point3d position;
	real_vector3d forward;
	real_vector3d translational_velocity;
	location game_location;
};

struct s_game_looping_sound_parameters
{
	e_game_looping_sound_state loop_state;
	bool use_alternate;
};

/* ---------- forward declarations */

enum string_id;
struct location;
union real_point3d;
union real_vector3d;
struct s_game_looping_sound_parameters;
struct s_platform_sound_playback_definition;
struct sound_source;
struct s_sound_tracker;
struct structure_bsp;
struct s_game_sound_deterministic_permutation;
struct s_game_sound_globals;
struct s_data_array;

/* ---------- classes */

class c_game_sound_impulse_parameters
{
public:
	c_game_sound_impulse_parameters(long definition_index, real scale);

	long submit_attached_sound(long object_index, short node_index, real_point3d const *position, real_vector3d const *forward);
	long submit_attached_sound_from_marker(long object_index, string_id marker_label);
	long submit_unattached_object_sound(long object_index, string_id marker_label);
	long submit_unattached_sound(sound_location const *location);
	long submit_unspatialized_sound();

	c_game_sound_impulse_parameters &set_playback_label(string_id playback_label)
	{
		m_playback_label = playback_label;

		return *this;
	}

	c_game_sound_impulse_parameters &set_deterministic_permutation(s_game_sound_deterministic_permutation const *deterministic_permutation)
	{
		m_deterministic_permutation = deterministic_permutation;

		return *this;
	}

private:
	string_id m_playback_label;
	long m_definition_index;
	real m_scale;
	s_game_sound_deterministic_permutation const *m_deterministic_permutation;
};

/* ---------- prototypes */

void game_sound_initialize(void);
void game_sound_dispose(void);
void game_sound_initialize_for_new_map(void);
void game_sound_dispose_from_old_map(void);
void game_looping_sound_delete(long looping_sound_index);
void scripted_sound_predict(long definition_index);
void scripted_sound_new(long definition_index, long source_object_index, real scale);
void scripted_sound_stop(long definition_index);
void scripted_foley_predict(long definition_index);
void scripted_looping_sound_start(long definition_index, long source_object_index, real scale);
void scripted_looping_sound_stop(long definition_index);
void scripted_looping_sound_set_scale(long definition_index, real scale);
void scripted_looping_sound_set_alternate(long definition_index, unsigned char alternate);
long unattached_looping_sound_start(long definition_index, long source_object_index, real scale);
void unattached_looping_sound_stop(long looping_sound_index);
void game_sound_update(real dt);
bool game_sound_scripted_dialog_is_playing(void);
void game_sound_reset_scripted_dialog_timer(void);
void game_sound_clear(void);
void game_sound_restore(void);
long unattached_impulse_sound_new(long definition_index, sound_location const *location, real scale);
long unspatialized_impulse_sound_new(long definition_index, real scale);

/* ---------- globals */

extern s_game_sound_globals *game_sound_globals;
extern s_data_array *game_looping_sound_data;
extern bool debug_sound_environment;
extern bool debug_sound_impulse_time;
extern bool background_sound_meter_display;
extern bool g_use_dynamic_object_obstruction;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct sound_attachment_data;
struct sound_source;

long game_looping_sound_new(long object_index, long definition_index, char const *marker_name, short function_index);
long scripted_sound_time(long definition_index);
bool track_object_impulse_sound(long object_index, sound_attachment_data const *attachment_data, sound_source *source);
void game_sound_set_mouth_aperture(long object_index, real mouth_aperture);
void compute_sound_obstruction(long local_player_index, sound_source *source, real distance);

#endif // __GAME_SOUND_H__
