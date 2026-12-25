#ifndef __GAME_ENGINE_H__
#define __GAME_ENGINE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "memory/static_arrays.h"
#include "text/unicode.h"

/* ---------- constants */

enum
{
	k_multiplayer_team_designator_count = k_multiplayer_team_count + 1,
	k_maximum_territories_flags = 8,
	k_maximum_candy_monitors = 100
};

/* game_engine_get_timer */
enum e_game_engine_timer
{
	_game_engine_timer_none = 0,
	_game_engine_timer_elapsed,
	_game_engine_timer_remaining,
	k_game_engine_timer_count
};

/* game_engine_interface_state.game_engine_type */
enum e_game_engine_interface_type
{
	_game_engine_interface_type_none = 0,
	_game_engine_interface_type_normal,
	_game_engine_interface_type_ctf,
	_game_engine_interface_type_assault
};

enum e_player_waypoint_action
{
	_player_waypoint_action_none = 0,
	_player_waypoint_action_firing,
	_player_waypoint_action_talking,
	_player_waypoint_action_taking_damage,
	_player_waypoint_action_ack_positive,
	_player_waypoint_action_ack_negative,
	k_player_waypoint_action_count
};

/* game_engine_get_player_value */
enum e_player_value
{
	_player_value_shield_vitality = 2
};

enum
{
	k_multiplayer_maximum_weapon_identifiers = 9
};

/* ---------- forward declarations */

enum string_id;
class c_game_statborg;
struct s_player_appearance;
union real_rgb_color;
struct s_player_configuration;
struct game_variant;
struct s_multiplayer_weapon_tracker;
struct s_waypoint_arrow_draw_data;
union real_point3d;

/* ---------- types */

struct s_player_waypoint_data
{
	bool last_living_location_valid;
	real_point3d last_living_location;
	short total_time_to_respawn_in_ticks;
	short current_time_to_respawn_in_ticks;
	char current_waypoint_action;
	char current_waypoint_action_timer;
	char next_waypoint_action;
};

struct s_simulation_player_netdebug_data
{
	bool is_host;
	byte pad1;
	word host_estimated_bps;
	word host_transmission_rate;
	word host_transmission_bps;
	word client_rtt_msec;
	word client_packet_rate;
	word client_bandwidth_bps;
	word client_packet_loss;
};

struct game_engine_interface_state
{
	long game_engine_type;
	bool has_teams;
	long score_max;
	wchar_t variant_name_string[32];
	bool timed_game;
	wchar_t time_left_string[8];
	real_rgb_color friendly_color;
	bool friendly_over_enemy;
	long friendly_player_index;
	long friendly_score;
	wchar_t friendly_score_string[8];
	bool enemy_score_available;
	long enemy_player_index;
	real_rgb_color enemy_color;
	long enemy_score;
	wchar_t enemy_score_string[8];
	bool arming_meter_available;
	real arming_meter_fraction;
	long territory_count;
	pixel32 territory_colors[k_maximum_territories_flags];
	real territory_thetas[k_maximum_territories_flags];
};

class c_candy_monitor_manager
{
public:
	struct s_candy_monitor
	{
		long spawned_object_index;
		short respawn_seconds;
		short abandoned_seconds;
	};

	void initialize_for_new_map();
	void initialize_for_new_round();
	void promote_to_simulation_authority();
	void update();
	void detach_object(long monitor_index, long object_index);
	bool object_is_monitored(long object_index);

private:
	long get_remapped_light_land_vehicle_from_setting_index(long definition_index, char setting_index, string_id *variant_name);
	long get_remapped_heavy_land_vehicle_from_setting_index(long definition_index, char setting_index, string_id *variant_name);
	long get_remapped_flying_vehicle_from_setting_index(long definition_index, char setting_index, string_id *variant_name);
	long get_remapped_turret_vehicle_from_setting_index(long definition_index, char setting_index, string_id *variant_name);
	long remap_vehicle_definition_by_classification(long definition_index, char classification, string_id *variant_name);
	long remap_equipment_definition_index(long definition_index);
	long remap_weapon_definition_index(long definition_index);
	void create_object(long monitor_index);
	long get_spawn_time_in_seconds(long monitor_index);

	c_static_array<s_candy_monitor, k_maximum_candy_monitors> m_candy_monitors;
};

/* ---------- prototypes */

bool game_engine_has_teams(void);
bool game_engine_allow_dynamic_lighting(void);
bool game_engine_running(void);
real game_engine_get_damage_multiplier(long attacker_player_index, long defender_player_index);
void game_engine_player_damaged_player(long attacking_player_index, long damaged_player_index, bool friendly_fire);
bool game_engine_should_spawn_player(long player_index);
void game_engine_player_added(long player_index);
void game_engine_initialize(void);
void game_engine_dispose(void);
void game_engine_initialize_for_new_map(void);
void game_engine_dispose_from_old_map(void);
void game_engine_update(void);
void game_engine_game_starting(void);
long game_engine_get_team_score(long team_index);
// does not compile yet: unsigned short *game_engine_get_place_string(statistic_buffer *);
void game_engine_get_score_string(long, long, unsigned short *);
long match_game_type(long game_engine_type, long game_type_count, short const *game_type);
void game_engine_player_killed(long killing_player_index, long killing_object_index, long dead_player_index, bool friendly_fire);
bool game_engine_player_is_out_of_lives(long player_index);
void game_engine_render_nav_points(long user_index);
void game_engine_player_depower_active_camo(long player_index);

/* ---------- globals */

extern real_point3d global_invalid_dead_point;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct game_engine_place;
struct game_statistics;
struct game_variant;
union real_argb_color;
union real_point2d;
struct scenario_player;
struct statistic_buffer;

void game_engine_game_ending(void);
real linear_to_non_linear_alpha(real linear_alpha);
long players_in_game(void);
bool multiple_teams_alive(void);
bool team_has_players(long team_index);
bool game_engine_should_end_game(void);
void game_engine_statistics_append(game_statistics *permanent_statistics, game_statistics *game_statistics);
void game_engine_handle_client_message(long player_index, void *encoded_message, short encoded_message_size);
void game_engine_handle_server_message(void *encoded_message, short encoded_message_size);
int sort_statistic_buffer(void const *buffer_1, void const *buffer_2);
int sort_statistic_buffer_ranking(void const *buffer_1, void const *buffer_2);
// does not compile yet: long populate_statistic_buffer(statistic_buffer *statistic_buffer, postgame_statistic statistic, bool inverse);
// does not compile yet: long postgame_statistic_get_rating(long player_index, postgame_statistic statistic, bool inverse);
// does not compile yet: long game_engine_stats_select_players_to_display(statistic_buffer *, postgame_statistic, long);
void get_postgame_hilite_colors(real_argb_color *normal, real_argb_color *column_hilite, real_argb_color *winner);
void game_engine_post_rasterize_post_game(void);
void game_engine_post_rasterize_objects(void);
void game_engine_post_rasterize(void);
void game_engine_update_player_always_invis(long player_index);
void game_engine_end_game(void);
void game_engine_update_non_deterministic(real seconds_elapsed);
bool game_engine_allow_pick_up(long unit_index, long item_index);
void game_show_score_team(long team_index, long message);
void game_show_score_you_ally_enemy(long player_index, long you_message, long ally_message, long enemy_message, long message_data);
void game_show_score_extended(long player_index, long message, long message_data);
void game_show_score(long player_index, long message);
long find_netgame_flags(real_point3d *location, real distance, real height_delta, short type, short team, long max, long *flags);
long find_netgame_flag(real_point3d *location, real distance, real height_delta, short type, short team);
long game_engine_player_get_team_index(long player_index);
void game_engine_prespawn_player_update(long player_index);
void game_engine_postspawn_player_update(long player_index);
bool game_engine_can_score(void);
bool game_engine_in_postgame(void);
real get_blink_alpha(void);
void game_engine_nonplayer_post_rasterize(void);
real game_engine_get_distance_rating_for_spawn(long player_index, scenario_player *starting_location);
real game_engine_get_starting_location_rating(long player_index, scenario_player *starting_location);
void game_engine_rasterize_message(unsigned short const *string, real alpha);
bool game_engine_picking_up(long unit_index, long item_index);
short game_engine_player_get_custom_motion_sensor_positions(long player_index, real_point2d *points, char *goal_indices, short max_points);
long get_flag_definition_index(void);
long get_ball_definition_index(void);
void game_engine_switch_to_postgame(void);
game_variant const *game_engine_get_variant(void);
bool game_engine_get_goal_in_use(short index);
real_point3d game_engine_get_goal_position(short index);
void game_engine_set_goal_position(short index, real_point3d *position, real vertical_offset, char *descriptor, long player_index, short team_index, long ignore_player_index);
void game_engine_clear_goal_position(short index);
bool game_engine_get_builtin_variant(char const *, game_variant *);
bool game_engine_infinite_grenades(long player_index);
bool game_engine_display_team_indicators(void);
bool game_engine_has_shield(long player_index);
long game_engine_remap_object_definition(long definition_index);
bool game_engine_man_out(long player_index);
bool game_engine_get_state_message(long player_index, unsigned short *buffer, long buffer_length);
void game_engine_state_message(long player_index, long message, long message_data);
real_rgb_color game_engine_player_get_change_color(long player_index);
bool game_engine_player_has_flag(long player_index);
unsigned short *get_place_name(game_engine_place place);
// does not compile yet: game_engine_place game_engine_get_place(long player_index, get_score_type get_score_type);
bool game_engine_hud_draw_motion_sensor(long player_index);
bool game_engine_test_flag(long flag);
bool game_engine_test_trait(long player_index, long trait);
long game_engine_did_player_win_default(long player_index);
long game_engine_did_player_win(long player_index);
game_variant *build_game_variant_slayer(game_variant *);
game_variant *build_game_variant_slayer_pro(game_variant *);
game_variant *build_game_variant_elimination(game_variant *);
game_variant *build_game_variant_phantoms(game_variant *);
game_variant *build_game_variant_endurance(game_variant *);
game_variant *build_game_variant_rockets(game_variant *);
game_variant *build_game_variant_snipers(game_variant *);
game_variant *build_game_variant_team_slayer(game_variant *);
game_variant *build_game_variant_oddball(game_variant *);
game_variant *build_game_variant_team_oddball(game_variant *);
game_variant *build_game_variant_reverse_tag(game_variant *);
game_variant *build_game_variant_accumulation(game_variant *);
game_variant *build_game_variant_juggernaut(game_variant *);
game_variant *build_game_variant_stalker(game_variant *);
game_variant *build_game_variant_king(game_variant *);
game_variant *build_game_variant_king_pro(game_variant *);
game_variant *build_game_variant_crazy_king(game_variant *);
game_variant *build_game_variant_team_king(game_variant *);
game_variant *build_game_variant_ctf(game_variant *);
game_variant *build_game_variant_ctf_pro(game_variant *);
game_variant *build_game_variant_invasion(game_variant *);
game_variant *build_game_variant_iron_ctf(game_variant *);
game_variant *build_game_variant_race(game_variant *);
game_variant *build_game_variant_rally(game_variant *);
game_variant *build_game_variant_team_race(game_variant *);
game_variant *build_game_variant_team_rally(game_variant *);
bool game_engine_hud_draw_messages(long player_index);
bool game_engine_player_has_stealth_weapon(long player_index);
void game_engine_weapon_fired(long player_index);
void ticks_to_unicode_time_string(long ticks, long count, unsigned short *buffer);
void game_engine_flag_reset(long weapon_index, real_point3d const *position);
void game_engine_variant_cleanup(game_variant *variant);
bool game_engine_allow_pause(void);
bool game_engine_draw_object_in_motion_sensor(long unit_index);
bool game_engine_allow_integrated_lights(long object_index);
bool game_engine_force_autopickup(long unit_index, long weapon_index);

#endif // __GAME_ENGINE_H__
