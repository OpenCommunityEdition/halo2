#ifndef __PLAYERS_H__
#define __PLAYERS_H__
#pragma once

/* ---------- headers */

#include "memory/data.h"
#include "game/game.h"
#include "input/controllers.h"
#include "saved_games/player_profile.h"

/* ---------- constants */

enum
{
	k_number_of_users = 4,
	MAXIMUM_NUMBER_OF_LOCAL_PLAYERS = 4,
	k_maximum_multiplayer_players = 16,
	k_shot_entries_per_player = 8
};

enum e_player_powerup
{
	_player_powerup_active_camouflage = 0,
	_player_powerup_full_spectrum_vision,
	k_player_powerup_count
};

/* Bit 6 is not used. */
enum e_player_flags
{
	_player_active_in_game_bit = 0,
	_player_left_game_bit,
	_player_blocking_teleporter_bit,
	_player_initial_spawn_bit,
	_player_action_suppress_primary_bit,
	_player_action_suppress_secondary_bit,
	_player_standing_in_teleporter_bit = 7,
	_player_standing_in_teleporter_teleported_bit,
	_player_griefer_boot_latch_bit,                  /* the button that boots a griefer is still down */
	_player_griefer_boot_ready_bit,                  /* it was up since the player died */
	_player_vehicle_entrance_ban_bit,
	_player_betrayed_by_griefer_bit,
	_player_play_coop_spawn_effect_bit,
	_player_sitting_out_bit
};

/* players_get_respawn_failure */
enum e_player_respawn_failure
{
	_player_respawn_failure_none = 0,
	_player_respawn_failure_editor,
	_player_respawn_failure_cinematic,
	_player_respawn_failure_waiting,
	_player_respawn_failure_combat,
	_player_respawn_failure_enemies,
	_player_respawn_failure_moving,
	_player_respawn_failure_vehicle,
	_player_respawn_failure_game_lost,
	k_player_respawn_failure_count
};

/* ---------- forward declarations */

enum e_controller_index;
enum string_id;
struct game_options;
struct object_placement_data;
struct unit_weapon_pickup_result;

/* ---------- types */

struct s_king_player_info
{
	short ticks_on_hill;
	short pad;
};

struct multiplayer_player_info
{
	real speed_multiplier;
	long player_display_index;
	short teleporter_index;
	char in_vehicle_timer;
	char without_unit_timer;
	char with_unit_timer;
	short player_display_count;
	short remaining_lives;
	long last_betrayer_player_index;
	long time_of_death;
	union
	{
		long target_player_index;                    /* slayer, kill in order */
		s_king_player_info king_player_info;
	};
};

struct s_player_shot_info
{
	short shot_id;
	byte damage_reporting_info;
	byte pad;
	long game_time;
};

struct player_datum
{
	short identifier;
	word flags;
	s_player_identifier player_identifier;
	long left_game_time;
	s_machine_identifier machine_identifier;
	short machine_index;
	short machine_user_index;
	e_controller_index machine_controller_index;
	e_controller_index controller_index;
	short user_index;
	short cluster_index;
	long unit_index;
	long dead_unit_index;
	long failed_teleport_unit_index;
	unsigned long latched_control_flags;             /* e_unit_control_flags */
	word latched_action_flags;                       /* e_player_action_flags */
	byte illegal_position_timer;
	char sword_exploit_timer;
	char melee_suppression_timer;
	s_player_configuration configuration;
	s_player_configuration desired_configuration;
	long respawn_timer;
	long respawn_penalty;
	long telefrag_timer;
	long respawn_timer_seconds;
	long aim_assist_object_index;
	long aim_assist_timestamp;
	short sprint_timer;
	short sprint_decay_timer;
	short vehicle_ban_timer;
	long cached_target_object_index;
	short cached_target_model_target_index;
	long cached_target_untargeted_ticks;
	long time_of_betrayal;
	long recently_spawned_timer;
	short powerup_durations[k_player_powerup_count];
	multiplayer_player_info multiplayer;
	byte unknown1BC[0x8];
	short friendly_fire_kills;
	byte unknown1C6[0x12];
	s_player_shot_info shot_info[k_shot_entries_per_player];
	short spawn_count;
};

struct s_player_information
{
	s_player_identifier identifier;
	s_player_configuration configuration;
};

class c_player_in_game_iterator
{
public:
	void begin(void);
	bool next(void);
	player_datum *get_datum(void);
	long get_index(void);

private:
	c_data_iterator<player_datum> m_player_iterator;
};

class c_player_with_unit_iterator
{
public:
	void begin(void);
	bool next(void);
	player_datum *get_datum(void);
	long get_index(void);

private:
	c_data_iterator<player_datum> m_player_iterator;
};

/* ---------- macros */

#define player_get(index) (DATUM_GET(player_data, index, player_datum))

#define USER_GET_UNIT_INDEX(user_index) \
	(players_user_is_active(user_index) ? player_get(player_index_from_user_index(user_index))->unit_index : NONE)

#define player_try_and_get(index) ((player_datum *)datum_try_and_get(player_data, index))

/* ---------- forward declarations */

struct game_player_options;
struct player_action;
union real_euler_angles2d;
union real_point3d;
union real_vector3d;
struct s_clan_identifier;
struct s_machine_identifier;
struct s_persistent_campaign_player;
struct s_player_action_context;
struct s_player_appearance;
struct s_player_configuration;
struct s_player_identifier;
struct s_player_information;
struct s_player_interaction;
struct simulation_update;

/* ---------- prototypes */

void players_initialize(void);
void players_dispose(void);
void players_initialize_for_new_map(void);
void players_dispose_from_old_map(void);
void players_initialize_for_new_structure_bsp(void);
void players_dispose_from_old_structure_bsp(void);
long player_new(long, long, char, bool, s_player_configuration const *);
void player_left_game(long player_index);
void player_delete(long player_index);
void player_build_aiming_vector_from_facing(long player_index, real_euler_angles2d const *desired_facing_angles, real_vector3d *aiming_vector);
short players_get_respawn_failure(void);
bool player_action_valid(player_action const *action);
void players_update_before_game(void);
void players_update_after_game(void);
bool players_all_are_dead(void);
bool players_any_are_dead(void);
bool players_any_are_in_the_air(void);
unsigned long const *players_get_combined_pvs_local(void);
unsigned long const *players_get_combined_pvs(void);
bool player_teleport(long player_index, long source_unit_index, real_point3d const *position);
long find_best_starting_location_index(long player_index);
bool player_handle_powerup(long player_index, short powerup_type, short duration_in_ticks);
void player_handle_powerup_minor(long player_index, short powerup_type, short minor_duration);
void test_player_teleport(long user_index, long source_user_index);
long players_first_active_user(void);
bool players_user_is_active(long user_index);
long player_index_from_user_index(long user_index);
long player_index_from_controller_index(char controller_index);
long players_next_active_user(long user_index);
void player_input_enable(bool enable);
long players_user_active_count(void);
long player_index_from_unit_index(long unit_index);
bool player_input_enabled(void);
void players_handle_deleted_object(long object_index);
void player_died(long player_index);
void players_debug_render(void);

/* ---------- globals */

extern s_data_array *player_data;
extern bool disable_player_rotation;
extern real player_rotation_scale;
extern bool debug_render_player_teleport;
extern bool debug_render_players;
extern long override_player_character_type;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_rgb_color;

long player_get_by_machine(long, long);
long players_count(void);
long players_using_controller_count(void);
bool players_using_controller(char);
char players_first_active_controller(void);
char players_next_active_controller(char);
void players_remap_user_controllers(void);
void placement_data_set_change_color(object_placement_data *placement_data, real_rgb_color const *color);
bool unit_should_autopick_weapon(long unit_index, long weapon_index);

#endif // __PLAYERS_H__
