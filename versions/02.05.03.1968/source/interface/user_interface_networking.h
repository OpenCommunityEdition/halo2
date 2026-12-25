#ifndef __USER_INTERFACE_NETWORKING_H__
#define __USER_INTERFACE_NETWORKING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "game/multiplayer_game_hopper.h"
#include "input/controllers.h"
#include "main/levels.h"
#include "networking/online/online_nat.h"

/* ---------- constants */

enum e_active_multiplayer_mode
{
	_active_multiplayer_mode_none = NONE,
	_active_multiplayer_mode_splitscreen_coop,
	_active_multiplayer_mode_splitscreen_custom,
	_active_multiplayer_mode_system_link_coop,
	_active_multiplayer_mode_system_link_custom,
	_active_multiplayer_mode_xbox_live_coop,
	_active_multiplayer_mode_xbox_live_custom,
	_active_multiplayer_mode_xbox_live_matchmaking,
	k_active_multiplayer_mode_count
};

enum e_squad_join_permission
{
	_permission_game_open = 0,
	_permission_game_invite,
	_permission_game_closed,
	k_number_of_squad_join_permissions
};

enum e_matchmaking_progress
{
	_matchmaking_progress_none = 0,
	_matchmaking_progress_failed,
	_matchmaking_progress_aborted,
	_matchmaking_progress_searching_for_match,
	_matchmaking_progress_assembling_match,
	_matchmaking_progress_setting_up_match,
	_matchmaking_progress_configuring_match,
	_matchmaking_progress_post_match,
	_matchmaking_progress_succeeded,

	k_number_of_matchmaking_progress_states
};

enum e_desired_multiplayer_mode
{
	_desired_multiplayer_mode_none = NONE,
	_desired_multiplayer_mode_coop,
	_desired_multiplayer_mode_unused1,
	_desired_multiplayer_mode_custom,
	_desired_multiplayer_mode_matchmaking,
	k_number_of_desired_multiplayer_modes
};

enum e_session_game_mode
{
	_session_game_mode_none = 0,
	_session_game_mode_browsing,
	_session_game_mode_matchmaking,
	_session_game_mode_pregame,
	_session_game_mode_ingame,
	_session_game_mode_unused5,
	_session_game_mode_postgame,
	_session_game_mode_joining,
	k_number_of_session_game_modes
};

enum e_session_join_result
{
	_session_join_result_in_progress = 0,
	_session_join_result_unused1,
	_session_join_result_aborted,
	_session_join_result_success,
	_session_join_result_failed_to_find_session,
	_session_join_result_qos_failed,
	_session_join_result_qos_decode_failed,
	_session_join_result_not_enough_space,
	_session_join_result_game_not_open,
	_session_join_result_incompatible_build,
	_session_join_result_target_is_in_matchmaking,
	_session_join_result_generic_error,
	k_number_of_session_join_results
};

/* ---------- forward declarations */

enum e_campaign_id;
enum e_life_cycle_matchmaking_result;
enum e_map_id;
enum e_network_game_start_mode;
enum e_session_game_start_status;
enum string_id;
struct _XONLINE_FRIEND;
struct s_available_session;
struct s_clan_identifier;
struct game_variant;
struct s_network_squad_status_data;
struct s_player_configuration;
struct s_player_identifier;
struct s_transport_qos_result;
struct s_transport_secure_identifier;

/* ---------- prototypes */

#endif // __USER_INTERFACE_NETWORKING_H__
