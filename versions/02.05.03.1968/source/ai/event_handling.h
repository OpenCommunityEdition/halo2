#ifndef __EVENT_HANDLING_H__
#define __EVENT_HANDLING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai_information.h"
#include "math/real_math.h"

/* ---------- constants */

enum
{
	_recipients_joint = 0,
	_recipients_clump,
	_recipients_friends,
	_recipients_all,
	NUMBER_OF_COMM_RANGES
};

enum e_sound_type
{
	_sound_type_speech = 0,
	_sound_type_bump,
	_sound_type_shooting,
	_sound_type_weapon_impact,
	_sound_type_weapon_detonation,
	_sound_type_environmental_noise,
	NUMBER_OF_SOUND_TYPES
};

/* ---------- types */

struct ai_spatial_effect
{
	short count;
	real_point3d position;
	long last_tick;
};

struct ai_sound_data
{
	short type;
	short volume;
	union
	{
		ai_spatial_effect spatial;
		ai_information_data comm;
	};
};

/* ---------- prototypes */

void actor_say(short, long, long, short, short, short, bool, ai_information_data *);
void actor_handle_bump(long actor_index, long source_unit_index);
void event_handling_initialize(void);
void handle_sound(long actor_source_index, long object_source_index, short recipients, bool test_audibility, ai_sound_data *sound);
void actor_handle_magic_sight(long actor_index, long pref_index);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct ai_information_data;
struct location;
union real_point3d;

unsigned long *calculate_pas(short source_cluster_index);
bool test_actor_audibility(long actor_index, long actor_source_index, unsigned long *pas, real_point3d *source_position, location *source_location, ai_sound_data *sound);
void clump_handle_sound(long clump_index, long actor_source_index, long object_source_index, bool test_audibility, unsigned long *pas, ai_sound_data *sound);
void actor_handle_sound(long actor_index, long actor_source_index, long object_source_index, long prop_ref_source_index, ai_sound_data *sound);
void actor_handle_speech(long actor_index, long source_actor_index, ai_information_data *comm);

#endif // __EVENT_HANDLING_H__
