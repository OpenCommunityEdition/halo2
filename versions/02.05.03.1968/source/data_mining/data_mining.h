#ifndef __DATA_MINING_H__
#define __DATA_MINING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

/* The indices of the event table; some of its names differ. */
enum e_data_mine_event
{
	_event_texture_stab = 0,
	_event_generic_text_location,
	_event_actor_behavior_change,
	_event_multiplayer_death,
	_event_multiplayer_game_start,
	_event_multiplayer_game_finish,
	_event_multiplayer_statistics,
	_event_game_crash,
	_event_sp_game_start,
	_event_sp_game_finish,
	_event_sp_game_map_reset,
	_event_sp_game_level_completed,
	_event_sp_game_checkpoint_save,
	_event_sp_game_checkpoint_load,
	_event_sp_game_player_death,
	_event_sp_game_actor_death_by_player,
	_event_sp_game_player_status,
	_event_sp_debug_menu_prompt,
	_event_sp_audio_scripted_sound_start,
	_event_sp_audio_scripted_sound_stop,
	_event_sp_audio_scripted_looping_sound_start,
	_event_sp_audio_scripted_looping_sound_stop,
	_event_sp_audio_unit_speech,
	_event_sp_game_equipment_pickup,
	_event_sp_game_weapon_pickup,
	_event_sp_game_ammo_pickup,
	_event_sp_game_grenade_pickup,
	_event_sp_game_weapon_reload,
	_event_sp_game_weapon_switch,
	_event_sp_unit_dialogue,
	_event_network_event_gamma,
	_event_qos_service_new,
	_event_map_loaded,
	_event_file_upload,
	_event_matchmaking_player_result
};

/* ---------- forward declarations */

enum e_data_mine_data_type;
enum e_online_nat_type;
enum e_xml_record_parse_result;
enum e_network_event_level;
struct file_reference;

struct player_datum;
union real_argb_color;
union real_point3d;
struct s_damage_aftermath_result_data;
struct s_data_mine_data_file_header;
struct s_data_mine_record;
struct game_variant;
struct s_mp_player_status;
struct s_player_positions_2;
struct s_record_data_type_member_description;
struct s_sp_player_death_3;
struct s_sp_player_status_3;
struct s_transport_qos_result;
struct s_unit_speech;
struct s_weapon_status;

/* ---------- types */

/* What a machine reports about one of its players after a matchmaking game. */
struct s_data_mine_matchmaking_player_result
{
	unsigned __int64 game_instance;
	long host_index;
	long peer_index;
	long hopper;
	long score;
	long standing;
	long player_experience;
	long player_experience_delta;
	long player_skill_level;
	long player_games_played_increment;
	long player_games_completed_increment;
	long player_games_won_increment;
	long team_index;
	long team_score;
	long team_standing;
	char xuid[64];
	char gamertag[64];
};

/* ---------- prototypes */

/* ---------- globals */

extern bool g_data_mine_delete_uploaded_zip_files;
extern unsigned long g_sp_debug_menu_update_interval;
extern unsigned long g_sp_player_update_interval;

#endif // __DATA_MINING_H__
