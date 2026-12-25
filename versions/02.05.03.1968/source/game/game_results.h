#ifndef __GAME_RESULTS_H__
#define __GAME_RESULTS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game.h"
#include "game/multiplayer_game_hopper.h"
#include "game/players.h"
#include "saved_games/game_variant.h"

/* ---------- constants */

enum
{
	k_maximum_game_results_events = 1000
};

enum e_game_results_statistic
{
	_game_results_statistic_games_played = 0,
	_game_results_statistic_games_quit,
	_game_results_statistic_games_disconnected,
	_game_results_statistic_games_completed,
	_game_results_statistic_games_won,
	_game_results_statistic_games_tied,
	_game_results_statistic_rounds_won,
	_game_results_statistic_kills,
	_game_results_statistic_assists,
	_game_results_statistic_deaths,
	_game_results_statistic_betrayals,
	_game_results_statistic_suicides,
	_game_results_statistic_most_kills_in_a_row,
	_game_results_statistic_seconds_alive,
	_game_results_statistic_ctf_flag_scores,
	_game_results_statistic_ctf_flag_grabs,
	_game_results_statistic_ctf_flag_carrier_kills,
	_game_results_statistic_ctf_flag_returns,
	_game_results_statistic_ctf_bomb_scores,
	_game_results_statistic_ctf_bomb_plants,
	_game_results_statistic_ctf_bomb_carrier_kills,
	_game_results_statistic_ctf_bomb_grabs,
	_game_results_statistic_ctf_bomb_returns,
	_game_results_statistic_oddball_time_with_ball,
	_game_results_statistic_oddball_unused,
	_game_results_statistic_oddball_kills_as_carrier,
	_game_results_statistic_oddball_ball_carrier_kills,
	_game_results_statistic_king_kills_from_hill,
	_game_results_statistic_king_kills_to_hill,
	_game_results_statistic_king_unused1,
	_game_results_statistic_king_unused2,
	_game_results_statistic_unused1,
	_game_results_statistic_unused2,
	_game_results_statistic_unused3,
	_game_results_statistic_unused4,
	_game_results_statistic_unused5,
	_game_results_statistic_unused6,
	_game_results_statistic_unused7,
	_game_results_statistic_juggernaut_kills,
	_game_results_statistic_juggernaut_kills_as_juggernaut,
	_game_results_statistic_juggernaut_total_control_time,
	_game_results_statistic_juggernaut_unused1,
	_game_results_statistic_juggernaut_unused2,
	_game_results_statistic_territories_taken,
	_game_results_statistic_territories_lost,
	k_game_results_statistic_count
};

enum e_game_results_damage_statistic
{
	_game_results_damage_statistic_kills = 0,
	_game_results_damage_statistic_deaths,
	_game_results_damage_statistic_betrayals,
	_game_results_damage_statistic_suicides,
	_game_results_damage_statistic_shots_fired,
	_game_results_damage_statistic_shots_hit,
	_game_results_damage_statistic_headshots,
	k_game_results_damage_statistic_count
};

enum e_game_results_player_vs_player_statistic
{
	_game_results_player_vs_player_statistic_kills = 0,
	_game_results_player_vs_player_statistic_deaths,
	k_game_results_player_vs_player_statistic_count
};

enum e_game_results_medal
{
	_game_results_medal_multiple_kill_2 = 0,
	_game_results_medal_multiple_kill_3,
	_game_results_medal_multiple_kill_4,
	_game_results_medal_multiple_kill_5,
	_game_results_medal_multiple_kill_6,
	_game_results_medal_multiple_kill_7_or_more,
	_game_results_medal_sniper_kill,
	_game_results_medal_collision_kill,
	_game_results_medal_bash_kill,
	_game_results_medal_stealth_kill,
	_game_results_medal_killed_vehicle,
	_game_results_medal_boarded_vehicle,
	_game_results_medal_grenade_stick,
	_game_results_medal_5_kills_in_a_row,
	_game_results_medal_10_kills_in_a_row,
	_game_results_medal_15_kills_in_a_row,
	_game_results_medal_20_kills_in_a_row,
	_game_results_medal_25_kills_in_a_row,
	_game_results_medal_ctf_flag_grab,
	_game_results_medal_ctf_flag_carrier_kill,
	_game_results_medal_ctf_flag_returned,
	_game_results_medal_ctf_bomb_planted,
	_game_results_medal_ctf_bomb_carrier_kill,
	_game_results_medal_ctf_bomb_defused,
	_game_results_medal_unused1,
	_game_results_medal_unused2,
	_game_results_medal_unused3,
	_game_results_medal_unused4,
	_game_results_medal_unused5,
	_game_results_medal_unused6,
	_game_results_medal_unused7,
	_game_results_medal_unused8,
	k_game_results_medal_count
};

enum e_game_results_tracked_damage_type
{
	_game_results_tracked_damage_unknown = 0,
	_game_results_tracked_damage_falling_damage,
	_game_results_tracked_damage_collision_damage,
	_game_results_tracked_damage_melee,
	_game_results_tracked_damage_explosion,
	_game_results_tracked_damage_magnum_pistol,
	_game_results_tracked_damage_plasma_pistol,
	_game_results_tracked_damage_needler,
	_game_results_tracked_damage_smg,
	_game_results_tracked_damage_plasma_rifle,
	_game_results_tracked_damage_battle_rifle,
	_game_results_tracked_damage_carbine,
	_game_results_tracked_damage_shotgun,
	_game_results_tracked_damage_sniper_rifle,
	_game_results_tracked_damage_beam_rifle,
	_game_results_tracked_damage_brute_plasma_rifle,
	_game_results_tracked_damage_rocket_launcher,
	_game_results_tracked_damage_flak_cannon,
	_game_results_tracked_damage_brute_shot,
	_game_results_tracked_damage_disintegrator,
	_game_results_tracked_damage_sentinel_beam,
	_game_results_tracked_damage_sentinel_rpg,
	_game_results_tracked_damage_energy_blade,
	_game_results_tracked_damage_frag_grenade,
	_game_results_tracked_damage_plasma_grenade,
	_game_results_tracked_damage_flag,
	_game_results_tracked_damage_bomb,
	_game_results_tracked_damage_ball,
	_game_results_tracked_damage_human_turret,
	_game_results_tracked_damage_plasma_turret,
	_game_results_tracked_damage_banshee,
	_game_results_tracked_damage_ghost,
	_game_results_tracked_damage_mongoose,
	_game_results_tracked_damage_scorpion,
	_game_results_tracked_damage_spectre_driver,
	_game_results_tracked_damage_spectre_gunner,
	_game_results_tracked_damage_warthog_driver,
	_game_results_tracked_damage_warthog_gunner,
	_game_results_tracked_damage_wraith,
	_game_results_tracked_damage_tank,
	_game_results_tracked_damage_bomb_explosion,
	_game_results_tracked_damage_unused1,
	_game_results_tracked_damage_unused2,
	_game_results_tracked_damage_unused3,
	_game_results_tracked_damage_unused4,
	k_game_results_tracked_damage_count
};

enum e_game_results_event_type
{
	_game_results_event_type_none = 0,
	_game_results_event_type_kill,
	_game_results_event_type_carry,
	_game_results_event_type_score,
	k_game_results_event_type_count
};

enum e_game_results_event_score_type
{
	_game_results_event_score_type_none = 0,
	_game_results_event_score_type_flag,
	_game_results_event_score_type_bomb,
	k_game_results_event_score_type_count
};

enum e_game_results_event_carry_type
{
	_game_results_event_carry_type_none = 0,
	_game_results_event_carry_type_flag,
	_game_results_event_carry_type_bomb,
	_game_results_event_carry_type_ball,
	_game_results_event_carry_type_koth,
	k_game_results_event_carry_type_count
};

/* ---------- forward declarations */

class c_bitstream;
struct s_player_appearance;

/* ---------- types */

struct s_integer_statistic
{
	word value : 15;
	word unused : 1;
};

struct s_integer_statistic_update
{
	word value : 15;
	word valid : 1;
};

struct s_game_results_player_data
{
	bool exists;
	char machine_index;
	s_player_identifier identifier;
	s_player_configuration configuration;
	char standing;
	char unknownA1;
	short score;
};

struct s_game_results_team_data
{
	bool exists;
	char standing;
	short score;
	short clan_skill_level;
	long clan_experience;
	s_clan_identifier clan_identifier;
};

struct s_game_results_machine_data
{
	s_machine_identifier identifier;
	bool exists;
	bool connected_to_host;
	bool host;
	bool initial_host;
	bool voluntary_quit;
};

struct s_game_results_damage_statistics
{
	bool valid;
	s_integer_statistic statistics[k_game_results_damage_statistic_count];
};

struct s_game_results_player_statistics
{
	s_integer_statistic statistics[k_game_results_statistic_count];
	s_integer_statistic medals[k_game_results_medal_count];
	s_game_results_damage_statistics damage[k_game_results_tracked_damage_count];
};

struct s_game_results_player_vs_player_statistics
{
	s_integer_statistic statistics[k_game_results_player_vs_player_statistic_count];
};

struct s_game_results_team_statistics
{
	s_integer_statistic statistics[k_game_results_statistic_count];
};

struct s_game_results_statistics
{
	s_game_results_player_statistics player[k_maximum_players];
	s_game_results_player_vs_player_statistics player_vs_player[k_maximum_players][k_maximum_players];
	s_game_results_team_statistics team[k_maximum_teams];
};

struct s_game_results_data_kill
{
	real_point3d killer_position;
	real_point3d dead_position;
	long kill_type;
};

struct s_game_results_data_score
{
	real_point3d position;
	long weapon_index;
	long type;
};

struct s_game_results_data_carry
{
	real_point3d position;
	long weapon_index;
	long type;
};

union s_game_results_data
{
	s_game_results_data_kill kill;
	s_game_results_data_score score;
	s_game_results_data_carry carry;
};

struct s_game_results_event
{
	char type;
	char player_references[2];
	s_game_results_data data;
	unsigned long time;
};

struct s_game_results_events
{
	s_game_results_event events[k_maximum_game_results_events];
};

struct s_game_results
{
	bool initialized;
	bool finalized;
	bool unreliable;
	e_network_game_hopper hopper_identifier;
	wchar_t hopper_name[k_language_count][k_hopper_maximum_name_length];
	bool hopper_ranked;
	bool hopper_team_based;
	bool hopper_clan_based;
	bool team_game;
	unsigned __int64 game_instance;
	game_variant game_variant;
	e_map_id map_id;
	char scenario_path[260];
	bool started;
	unsigned long start_time;
	bool finished;
	unsigned long finish_time;
	bool migrated_to_group;
	bool migrated_solo;
	bool simulation_aborted;
	s_game_results_player_data players[k_maximum_players];
	s_game_results_team_data teams[k_maximum_teams];
	s_game_results_statistics statistics;
	s_game_results_events events;
	s_game_results_machine_data machines[k_maximum_machines];
};

class c_game_results :
	public s_game_results
{
public:
	s_machine_identifier const *get_local_machine_identifier(void) const;
	long get_local_machine_index(void) const;
	long get_machine_index(s_machine_identifier const *machine_identifier) const;
	long get_host_machine_index(void) const;
	long add_machine(s_machine_identifier const *machine_identifier);
	void fixup_player_machine_references(void);
	bool validate(void) const;
};

struct s_game_results_incremental
{
	bool finalized;
	bool started;
	unsigned long start_time;
	bool finished;
	unsigned long finish_time;
	s_game_results_player_data players[k_maximum_players];
	s_game_results_team_data teams[k_maximum_teams];
	s_game_results_statistics statistics;
	s_game_results_machine_data machines[k_maximum_machines];
};

struct s_game_results_player_data_update
{
	bool valid;
	bool data_valid;
	s_game_results_player_data data;
};

struct s_game_results_team_data_update
{
	bool valid;
	bool data_valid;
	s_game_results_team_data data;
};

struct s_game_results_machine_data_update
{
	bool valid;
	s_game_results_machine_data data;
};

struct s_game_results_damage_statistics_update
{
	bool valid;
	s_integer_statistic_update statistics[k_game_results_damage_statistic_count];
};

struct s_game_results_player_statistics_update
{
	bool statistics_valid;
	s_integer_statistic_update statistics[k_game_results_statistic_count];
	bool medals_valid;
	s_integer_statistic_update medals[k_game_results_medal_count];
	s_game_results_damage_statistics_update damage[k_game_results_tracked_damage_count];
};

struct s_game_results_player_vs_player_statistics_update
{
	bool valid;
	s_integer_statistic_update statistics[k_game_results_player_vs_player_statistic_count];
};

struct s_game_results_team_statistics_update
{
	bool valid;
	s_integer_statistic_update statistics[k_game_results_statistic_count];
};

struct s_game_results_statistics_update
{
	s_game_results_player_statistics_update players[k_maximum_players];
	s_game_results_player_vs_player_statistics_update player_vs_player[k_maximum_players][k_maximum_players];
	s_game_results_team_statistics_update teams[k_maximum_teams];
};

struct s_game_results_incremental_update
{
	bool started;
	unsigned long start_time;
	bool finalized;
	unsigned long finish_time;
	s_game_results_player_data_update players[k_maximum_players];
	s_game_results_team_data_update teams[k_maximum_teams];
	s_game_results_statistics_update statistics;
	s_game_results_machine_data_update machines[k_maximum_machines];
};

/* ---------- prototypes */

#endif // __GAME_RESULTS_H__
