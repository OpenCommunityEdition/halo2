#ifndef __WEAPONS_H__
#define __WEAPONS_H__
#pragma once

/* ---------- headers */

#include "animations/animation_id.h"
#include "cseries/cseries.h"
#include "items/items.h"
#include "math/real_math.h"
#include "memory/static_arrays.h"
#include "objects/objects.h"

/* ---------- constants */

enum
{
	k_barrels_per_weapon_datum = 2,
	k_magazines_per_weapon_datum = 2,
	k_triggers_per_weapon_datum = 2
};

enum
{
	_magazine_idle = 0,
	_magazine_reloading_single,
	_magazine_reloading_continuous_starting,
	_magazine_reloading_continuous_underway,
	_magazine_reloading_continuous_ending,
	_magazine_unchambered,
	_magazine_chambering,
	NUMBER_OF_WEAPON_MAGAZINE_STATES
};

enum
{
	_barrel_state_idle = 0,
	_barrel_state_firing,
	_barrel_state_locked_recovering,
	_barrel_state_recovering,
	k_barrel_state_count
};

enum
{
	_weapon_barrel_fire_bit = 0,
	_weapon_barrel_create_projectiles_bit,
	_weapon_barrel_destroyed_bit,
	_weapon_barrel_blurred_bit,
	_weapon_barrel_fired_before_charging_bit,
	_weapon_barrel_damaged_bit,
	_weapon_barrel_did_empty_click_bit,
	_weapon_barrel_did_firing_effect_this_burst_bit,
	k_weapon_barrel_flag_count
};

enum
{
	_trigger_state_idle = 0,
	_trigger_state_charging,
	_trigger_state_charged,
	_trigger_state_tracking,
	_trigger_state_spewing,
	_trigger_state_locking,
	_trigger_state_locked,
	_trigger_state_safe_tracking,
	k_trigger_state_count
};

enum
{
	_weapon_trigger_released_since_last_shot_bit = 0,
	_weapon_trigger_destroyed_bit,
	_weapon_trigger_fired_before_charging_bit,
	_weapon_trigger_did_primary_autofire_action_bit,
	_weapon_trigger_did_secondary_autofire_action_bit,
	_weapon_trigger_spewing_bit,
	_weapon_trigger_charge_from_predicted_trigger_bit,
	_weapon_trigger_held_from_script_bit,
	k_weapon_trigger_flag_count
};

enum
{
	_weapon_state_idle = 0,
	_weapon_state_primary_recoil,
	_weapon_state_secondary_recoil,
	_weapon_state_primary_chamber,
	_weapon_state_secondary_chamber,
	_weapon_state_primary_reload,
	_weapon_state_secondary_reload,
	_weapon_state_primary_charged,
	_weapon_state_secondary_charged,
	_weapon_state_ready,
	_weapon_state_put_away,
	NUMBER_OF_WEAPON_STATES
};

enum e_weapon_flags
{
	_weapon_create_projectiles_bit = 0,
	_weapon_overheated_bit,
	_weapon_overheated_exit_bit,
	_weapon_overheat_recoil_bit,
	_weapon_power_changing_bit,
	_weapon_turned_on_bit,
	_weapon_multiplayer_tracking_bit,
	_weapon_multiplayer_inventory_flag,
	_weapon_game_engine_first_bit,
	_weapon_game_engine_last_bit = 11,
	k_weapon_flags_count
};

enum e_weapon_control_flags
{
	_weapon_control_power_toggle_bit = 0,
	_weapon_control_primary_trigger_bit,
	_weapon_control_secondary_trigger_bit,
	_weapon_control_primary_predicted_trigger_bit,
	_weapon_control_secondary_predicted_trigger_bit,
	_weapon_control_user_busy_bit,
	_weapon_control_zoomed_bit,
	_weapon_control_empty_click_bit,
	_weapon_control_tertiary_trigger_bit,
	k_weapon_control_flags_count
};

enum
{
	_first_person_animation_time_end = 0,
	_first_person_animation_time_interruptable,
	_first_person_animation_time_key,
	_first_person_animation_time_key_or_end,
	NUMBER_OF_FIRST_PERSON_ANIMATION_TIME_MODES
};

/* ---------- forward declarations */

enum string_id;
enum e_unit_messages;
struct s_aim_assist_targeting_result;
struct s_animation_key_event;
struct s_scenario_weapon;

/* ---------- types */

union real_point3d;
union real_vector3d;

typedef c_flags<e_weapon_control_flags, unsigned short, k_weapon_control_flags_count> c_weapon_control_flags;

struct weapon_barrel
{
	char firing_idle_ticks;
	char state;
	short state_timer;
	unsigned short flags;
	unsigned short fire_count;
	unsigned short firing_effects_used_flags;
	short firing_effect_index;
	short firing_effect_shots_remaining;
	short sequential_non_tracer_rounds;
	real rate_of_fire;
	real ejection_port_position;
	real illumination;
	real current_error;
	real angle_change_scale;
	real bonus_shot_fraction;
	real recovery_overflow;
	unsigned short bonus_shot_count;
	byte staggered_marker_offset;
	byte pad;
	long effect_index;
};

struct weapon_trigger
{
	char state;
	byte pad;
	short state_timer;
	unsigned long flags;
	long charging_effect_index;
};

struct weapon_magazine
{
	short state;
	short state_timer;
	short original_time;
	short rounds_inventory;
	short rounds_loaded;
	short rounds_fractional_recharged;
	short reload_timer;
	short reload_duration;
};

struct weapon_first_person_emulation
{
	long graph_index;
	c_animation_id animation_id;
	real animation_time;
};

struct _weapon_datum
{
	c_flags_no_init<e_weapon_flags, unsigned short, k_weapon_flags_count> flags;
	c_flags_no_init<e_weapon_control_flags, unsigned short, k_weapon_control_flags_count> control_flags;
	byte primary_trigger;
	byte last_primary_trigger;
	byte last_hill_or_valley;
	char primary_trigger_direction;
	char primary_trigger_down_ticks;
	byte barrel_spin;
	byte pad;
	char tracked_model_target_index;
	long state;
	short state_timer;
	short multiplayer_weapon_identifier;
	real heat;
	real age;
	real overcharged;
	real current_power;
	real desired_power;
	long tracked_object_index;
	real recoil_angular_velocity;
	short recoil_recovery_time;
	short turn_on_timer;
	short shots_until_demotion;
	short alternate_shots_loaded;
	weapon_barrel barrels[k_barrels_per_weapon_datum];
	weapon_trigger triggers[k_triggers_per_weapon_datum];
	weapon_magazine magazines[k_magazines_per_weapon_datum];
	long overheated_effect_index;
	long game_time_last_fired;
	long tracked_object_last_target_acquisition_time;
	weapon_first_person_emulation first_person_emulation;
};

struct weapon_datum
{
	long definition_index;
	_object_datum object;
	_item_datum item;
	_weapon_datum weapon;
};

struct weapon_interface_magazine_state
{
	bool reloading;
	bool can_fire;
	short rounds_loaded;
	short rounds_loaded_maximum;
	short rounds_inventory;
	short rounds_inventory_maximum;
};

struct weapon_interface_state
{
	real heat;
	real age;
	bool overheated;
	bool fired;
	real barrel_spin;
	bool charged_plasma_pistol;
	bool lock_available;
	bool locking;
	bool locked;
	real locking_theta;
	real_point3d lock_point;
	short magazine_count;
	weapon_interface_magazine_state magazines[k_magazines_per_weapon_datum];
};

/* ---------- macros */

#define weapon_get(index) ((weapon_datum *)object_get_and_verify_type(index, _object_mask_weapon))
#define weapon_try_and_get(index) ((weapon_datum *)object_try_and_get_and_verify_type(index, _object_mask_weapon))

/* ---------- prototypes */

long weapon_place(long weapon_index, s_scenario_weapon *scenario_weapon);
bool weapon_new(long weapon_index);
bool weapon_update(long weapon_index);
string_id weapon_get_label(long weapon_index);
bool weapon_handle_potential_inventory_item(long weapon_index, long item_index, long local_player_parent_index, short *rounds_picked_up);
void weapon_ready(long weapon_index);
bool weapon_put_away(long weapon_index, bool immediate);
void weapon_owner_update(long weapon_index, c_weapon_control_flags control_flags, real primary_trigger);
void weapon_build_weapon_interface_state(long weapon_index, weapon_interface_state *state);
bool weapon_reloading(long weapon_index);
bool weapon_aim(long weapon_index, short trigger_index, real_point3d const *origin, real_point3d const *target_point, bool lob, real_vector3d *result_aim_vector, real *result_ticks, real *result_distance, bool *result_linear);
real weapon_estimate_time_to_target(long weapon_index, short barrel_index, real target_distance);
bool weapon_can_be_fired(long weapon_index);
bool weapon_useful(long weapon_index);
real weapon_compute_movement_penalty(long weapon_index, bool forward, bool zoomed);
short weapon_rotate_zoom_level(long weapon_index, short zoom_level);
real weapon_get_zoom_magnification(long weapon_index, short zoom_level);
bool weapon_must_be_readied(long weapon_index);
bool weapon_prevents_melee_attack(long weapon_index);
bool weapon_prevents_grenade_throwing(long weapon_index);
void weapon_stop_reload(long weapon_index);
bool weapon_overcharged(long weapon_index);
void weapon_set_total_rounds(long weapon_index, short *rounds_array);
void weapon_set_current_amount(long weapon_index, real current_amount);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct real_orientation;

void weapons_initialize(void);
void weapons_initialize_for_new_map(void);
void weapons_dispose_from_old_map(void);
void weapons_dispose(void);
void weapon_delete(long weapon_index);
void weapon_owner_submit_reload_action(long weapon_index, short magazine_index);
void weapon_export_function_values(long weapon_index);
void weapon_preprocess_node_orientations(long weapon_index, real_orientation *node_orientations);
void weapon_set_integrated_light_power(long weapon_index, real light_power);
real weapon_get_field_of_view(long weapon_index, real default_field_of_view, short zoom_level);
void weapon_melee_attack(long weapon_index);
bool weapon_is_flag(long weapon_index);

#endif // __WEAPONS_H__
