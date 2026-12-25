#ifndef __PLAYER_PROFILE_H__
#define __PLAYER_PROFILE_H__
#pragma once

/* ---------- headers */

#include "game/campaign.h"
#include "input/controllers.h"
#include "math/color_math.h"
#include "memory/static_arrays.h"
#include "objects/object_constants.h"

/* ---------- constants */

enum
{
	k_maximum_player_profile_name_length = 12,
	k_player_profile_single_player_level_count = 16,
	k_number_of_default_profiles = 2,

	k_number_of_foreground_emblems = 64,
	k_number_of_background_emblems = 32,

	k_default_look_sensitivity = 3
};

enum e_player_color_index
{
	_player_color_none = NONE,
	_player_color_first = 0,
	_player_color_00 = _player_color_first,
	_player_color_01,
	_player_color_02,
	_player_color_03,
	_player_color_04,
	_player_color_05,
	_player_color_06,
	_player_color_07,
	_player_color_08,
	_player_color_09,
	_player_color_10,
	_player_color_11,
	_player_color_12,
	_player_color_13,
	_player_color_14,
	_player_color_15,
	_player_color_16,
	_player_color_17,
	k_player_color_index_count,

	k_default_primary_color = _player_color_10,
	k_default_secondary_color = _player_color_00,
	k_default_tertiary_color = _player_color_00,
	k_default_quaternary_color = _player_color_10
};

enum e_player_character_type
{
	_player_character_type_none = NONE,
	_player_character_type_masterchief = 0,
	_player_character_type_dervish,
	_player_character_type_spartan,
	_player_character_type_elite,
	k_player_character_type_count
};

/* s_emblem_info.flags */
enum e_emblem_info_flags
{
	_emblem_info_flag_alternate_foreground_channel_off = 0,
	_emblem_info_flag_flip_foreground,
	_emblem_info_flag_flip_background,
	_emblem_info_flag_always_visible,
	k_emblem_info_flags_count
};

/* player_profile.flags; the high byte is the index of a default profile */
enum e_profile_flags
{
	_profile_is_default_bit = 0,
	k_profile_flags_count
};

/* ---------- forward declarations */

struct player_profile;

/* ---------- types */

typedef c_enum<e_player_color_index, char, _player_color_none, k_player_color_index_count> c_player_color_index;
typedef c_enum<e_player_character_type, char, _player_character_type_none, k_player_character_type_count> c_player_character_type;

struct s_emblem_info
{
	byte foreground_emblem_index;
	byte background_emblem_index;
	c_flags_no_init<e_emblem_info_flags, byte, k_emblem_info_flags_count> flags;
	byte pad3;
};

struct s_player_appearance
{
	c_player_color_index change_color_index[k_object_change_color_count];
	c_player_character_type player_character_type;
	s_emblem_info emblem_info;
	byte unknown9;                                /* no array: the functions with one of these on the stack have no security cookie */
	byte unknownA;
	byte unknownB;
	long unknownC;
};

struct s_controller_settings
{
	byte button_preset;                           /* e_button_preset */
	byte joystick_preset;                         /* e_joystick_preset */
	byte look_sensitivity;
	bool invert_look;
	bool vibration_disabled;
	bool flight_stick_aircraft_controls;
	bool autocenter;
	bool ingame_help_disabled;
};

struct player_profile
{
	wchar_t player_name[k_maximum_player_profile_name_length];
	short primary_color_index;
	word flags;                                   /* e_profile_flags */
	char single_player_map_flags[k_player_profile_single_player_level_count];
	short last_single_player_map_played;
	s_controller_settings controller_settings;
};

/* ---------- prototypes */

void player_profiles_initialize(void);
void player_profiles_dispose(void);
void player_profiles_enumerate_available_to_controller(char controller_index, word *profile_count, long *const profile_indices, bool include_default_profiles);
long player_profile_new(char controller_index, wchar_t *const name);
void player_profile_delete(long player_profile_index);
bool player_profile_get(long player_profile_index, player_profile *profile);
void player_profile_save(long player_profile_index, player_profile *profile);
real_argb_color player_profile_get_argb_color(long index);
word player_profile_number_of_available_primary_colors(void);
real_rgb_color player_profile_get_rgb_color(long index);
long player_profile_get_random_good_color(void);
long player_profile_get_random_color(void);
void player_profile_save_last_level_played(char controller_index, long level);
void player_profile_save_level_completed(char controller_index, long level, long difficulty);
void player_profile_get_highest_completed_solo_level(player_profile *profile, short *level, short *difficulty);
void player_profile_create_from_command_line(char const *name, short look_sensitivity, short primary_color_index, bool invert_look);

#endif // __PLAYER_PROFILE_H__
