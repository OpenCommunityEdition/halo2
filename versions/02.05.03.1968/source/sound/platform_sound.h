#ifndef __PLATFORM_SOUND_H__
#define __PLATFORM_SOUND_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math_types.h"
#include "sound/sound_preferences.h"

/* ---------- constants */

enum
{
	MAXIMUM_SOUND_SOURCES = 188,
	MAXIMUM_SOUND_VOICES = 64
};

enum e_platform_sound_source_state
{
	_sound_source_idle = 0,
	_sound_source_stopping,
	_sound_source_playing,
	_sound_source_full,
	k_number_of_sound_source_states,

	k_needs_packet_states = FLAG(_sound_source_playing) | FLAG(_sound_source_full)
};

enum e_platform_sound_source_bit
{
	_platform_sound_source_suppress_default_output_bit = 0,
	k_number_of_platform_sound_source_flags
};

enum e_platform_sound_output_effect
{
	_platform_sound_output_effect_none = 0,
	_platform_sound_output_front_speakers,
	_platform_sound_output_rear_speakers,
	_platform_sound_output_center_speakers,
	k_number_of_platform_sound_output_effects
};

/* ---------- forward declarations */

struct sound_environment;

/* ---------- types */

struct s_platform_sound_source_properties
{
	real pitch;
	real gain;
	real reverb_damping_factor;
	real first_person_gain;
	short output_3d_channel_index;
	real output_3d_gain;
	long hardware_synch_id;
	unsigned long flags;
	unsigned short output_effect;
};

struct s_platform_sound_voice_properties
{
	real minimum_distance;
	real maximum_distance;
	real inner_cone_angle;
	real outer_cone_angle;
	real outer_cone_gain;
	real reverb_damping_factor;
	real doppler_factor;
	real doppler_shift;
};

/* The sources are sorted by state, and the indices of each type of source are in a row. */
struct s_platform_sound_status
{
	unsigned long sources_by_state[k_number_of_sound_source_states][BIT_VECTOR_SIZE_IN_LONGS(MAXIMUM_SOUND_SOURCES)];
	short source_first_indices[k_number_of_sound_source_states];
	short source_last_indices[k_number_of_sound_source_states];
	unsigned long available_voices[BIT_VECTOR_SIZE_IN_LONGS(MAXIMUM_SOUND_VOICES)];
};

struct platform_sound_listener_properties
{
	real_point3d position;
	real_vector3d forward;
	real_vector3d up;
	real_vector3d translational_velocity;
	sound_environment const *environment;
};

#endif // __PLATFORM_SOUND_H__
