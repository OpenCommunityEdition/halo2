#ifndef __UNIT_DIALOGUE_H__
#define __UNIT_DIALOGUE_H__
#pragma once

/* ---------- headers */

#include "ai/event_handling.h"
#include "cseries/cseries.h"
#include "sound/game_sound_deterministic.h"

/* ---------- constants */

enum
{
	_dialogue_priority_none = 0,
	_dialogue_priority_recall,
	_dialogue_priority_idle,
	_dialogue_priority_comment,
	_dialogue_priority_idle_response,
	_dialogue_priority_postcombat,
	_dialogue_priority_combat,
	_dialogue_priority_status,
	_dialogue_priority_respond,
	_dialogue_priority_warn,
	_dialogue_priority_act,
	_dialogue_priority_react,
	_dialogue_priority_involuntary,
	_dialogue_priority_scream,
	_dialogue_priority_scripted,
	_dialogue_priority_death,
	k_dialogue_priority_count
};

/* The involuntary vocalizations, see ai_dialogue_get_involuntary_vocalization_index. */
enum
{
	_vocalization_death_default = 0,
	_vocalization_death_impact,
	_vocalization_death_massive,
	_vocalization_death_tormented,
	_vocalization_death_headshot,
	_vocalization_death_silent,
	_vocalization_death_dramatic,
	_vocalization_pain_default,
	_vocalization_pain_medium,
	_vocalization_pain_major,
	_vocalization_pain_shield,
	_vocalization_pain_impact,
	_vocalization_scream_flee = 12,
	_vocalization_scream_cower = 13,
	_vocalization_scream_fall = 14,
	_vocalization_roar_berserk = 16,
	_vocalization_postcombat = 17,
	_vocalization_roar_melee = 18,
	_vocalization_roar_meleeleap = 19,
	_vocalization_stun = 20,
	_vocalization_scream_reanimate = 21
};

/* ---------- types */

struct damage_data;

enum string_id;

struct unit_speech_item
{
	short priority;
	short vocalization_index;
	long sound_definition_index;
	short ai_notification_delay;
	short pause_time;
	s_game_sound_deterministic_permutation deterministic_permutation;
	short pad;
	long vocalization_record_index;
	ai_information_packet ai;
};

struct s_unit_speech
{
	long dialogue_index;
	string_id designator;
	string_id dialogue_effect_id;
	unit_speech_item current;
	short damage_minor_decay_timer;
	short damage_minor_sounds;
	short damage_minor_timer;
	short damage_major_timer;
	long last_speech_finished_time;
	bool played;
	bool notified_ai;
	bool finished;
	byte pad;
	short sound_timer;
	short ai_delay_timer;
	short post_delay_timer;
	short pad2;
	long impulse_sound_index;
};

/* ---------- prototypes */

short unit_test_speech(long unit_index, short priority, bool allow_recursive_lookup, bool allow_queue, long *unit_last_speech_time, short *vocalization_type_reference, long *sound_definition_index_reference);
void unit_speak(long unit_index, short play_type, unit_speech_item *speech_item);
void unit_notify_impulse_sound(long unit_index, long sound_definition_index, long impulse_sound_index);
bool unit_is_speaking(long unit_index);
bool unit_make_damage_sound(long unit_index, damage_data *damage_data, bool died, bool died_instantly, real body_damage, real shield_damage);
bool unit_scream(long unit_index, short scream_type, short vocalization_index, ai_information_packet *ai_packet);
bool unit_scream(long unit_index, short scream_type, short vocalization_index, short priority, ai_information_packet *ai_packet);
void unit_dialogue_update(long unit_index);
char *unit_describe_speech(long unit_index, bool verbose, short buffer_length, char *buffer);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void unit_dialogue_determine_variant(long unit_index);
char const *unit_get_speech_priority_name(short priority);
short unit_get_speech_priority_by_name(char const *name);

#endif // __UNIT_DIALOGUE_H__
