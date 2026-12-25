#ifndef __SQUADS_H__
#define __SQUADS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai_reference_frame.h"
#include "ai/behavior.h"
#include "ai/zone.h"
#include "memory/data.h"
#include "memory/static_arrays.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	_actor_starting_location_initially_asleep_bit = 0,
	_actor_infection_form_explode_bit,
	_actor_swarm_lock_on_position_bit,
	_actor_starting_location_always_place_bit,
	_actor_starting_location_initially_hidden_bit,
	k_actor_starting_location_flags_count
};

enum
{
	_ai_placement_seat_preference_default_bit = 0,
	_ai_placement_seat_preference_passenger_bit,
	_ai_placement_seat_preference_gunner_bit,
	_ai_placement_seat_preference_driver_bit,
	_ai_placement_seat_preference_small_cargo_bit,
	_ai_placement_seat_preference_large_cargo_bit,
	_ai_placement_seat_preference_no_driver_bit,
	_ai_placement_seat_preference_no_vehicle_bit,
	k_ai_placement_seat_preference_count
};

enum
{
	_actor_starting_movement_default = 0,
	_actor_starting_movement_climb,
	_actor_starting_movement_flying,
	k_actor_starting_movement_modes
};

/* squad_definition.flags */
enum
{
	_squad_unused_bit = 0,
	_squad_never_search_bit,
	_squad_timer_starts_immediately_bit,
	_squad_delay_forever_bit,
	_squad_magic_sight_after_timer_bit,
	_squad_automatic_migration_bit,
	_squad_blind_bit = 8,
	_squad_deaf_bit,
	_squad_braindead_bit,
	_squad_3d_firing_positions_bit,
	_squad_initially_placed_bit,
	_squad_units_not_enterable_by_player_bit,
	NUMBER_OF_SQUAD_FLAGS
};

enum
{
	_squad_major_upgrade_normal = 0,
	_squad_major_upgrade_few,
	_squad_major_upgrade_many,
	_squad_major_upgrade_none,
	_squad_major_upgrade_all,
	NUMBER_OF_SQUAD_MAJOR_UPGRADE_TYPES
};

/* squad_datum.flags */
enum e_squad_runtime_flags
{
	_squad_runtime_blind_bit = 0,
	_squad_runtime_deaf_bit,
	_squad_runtime_placed_bit,
	_squad_runtime_sighted_player_bit,
	_squad_runtime_sighted_enemy_bit,
	_squad_runtime_enemy_visible_bit,
	_squad_runtime_orders_locked_bit,
	_squad_runtime_active_bit,
	_squad_runtime_status_dirty_bit,
	_squad_runtime_force_active_bit,
	k_squad_runtime_flags_count
};

enum
{
	_squad_area_infantry = 0,
	_squad_area_vehicle,
	_squad_area_any
};

enum
{
	MAXIMUM_DYNAMIC_AREAS_PER_SQUAD = 10
};

/* ---------- macros */

#ifndef DEBUG
#define squad_debug_print_orders(squad_index, new_order_index) ((void)0)
#define squad_group_debug_print_orders(squad_group_index, new_order_index) ((void)0)
#endif

/* ---------- forward declarations */

struct actor_datum;
struct orders_definition;
struct scenario;

/* ---------- types */

struct actor_starting_location_definition
{
	c_old_string_id name;
	ai_point3d position;
	real_euler_angles2d facing_angles;
	unsigned long flags;
	short character_palette_index;
	short weapon_palette_index;
	short secondary_weapon_palette_index;
	byte unknown26[0x2];
	short vehicle_type_index;
	short seat_preference;
	short grenade_type;
	short swarm_count;
	string_id variant_name;
	string_id vehicle_variant_name;
	real initial_movement_distance;
	short emitter_index;
	short initial_movement_mode;
	char placement_script_name[32];
	short placement_script_index;
};

struct squad_definition
{
	char name[32];
	unsigned long flags;
	short team_index;
	short parent_index;
	real squad_delay_timer;
	short normal_diff_count;
	short insane_diff_count;
	short major_upgrade;
	byte unknown32[0x2];
	short vehicle_type_index;
	short character_palette_index;
	short initial_zone_index;
	byte unknown3A[0x2];
	short weapon_palette_index;
	short secondary_weapon_palette_index;
	short grenade_type;
	short initial_orders_index;
	string_id vehicle_variant_name;
	tag_block starting_locations;
	char placement_script_name[32];
	short placement_script_index;
};

struct squad_group_definition
{
	char name[32];
	short parent_index;
	short initial_orders_index;
};

struct squad_datum
{
	short identifier;
	short flags;
	real major_upgrade_error;
	short original_count;
	short current_count;
	short current_swarm_count;
	real current_strength_fraction;
	short prebattle_living_count;
	short current_in_combat_count;
	real_point3d mean_position;
	short spawn_count;
	char highest_combat_status;
	short remain_active_timer;
	short orders_index;
	long orders_start_time;
	char num_dynamic_areas;
	zone_area_ref current_areas[MAXIMUM_DYNAMIC_AREAS_PER_SQUAD];
	long last_dynamic_area_update_time;
	bool orders_in_secondary;
	short next_order_index;
	short next_order_timer;
	short next_order_dialogue_type;
	long first_actor_index;
	long parent_index;
	long first_vehicle_index;
	short next_sibling_index;
	char team_index;
	long last_active_time;
	short ticks_outside_of_pvs;
	short runtime_structure_bsp_reference_index;
	long follow_target_unit_index;
	c_static_flags<k_behavior_names_count> style_bitvector;
};

struct squad_group_datum
{
	short identifier;
	long first_group_child_index;
	long first_leaf_child_index;
	long next_sibling_index;
	long parent_index;
	short orders_index;
	bool orders_locked;
	long orders_start_time;
	short next_order_index;
	short next_order_timer;
	short next_order_dialogue_type;
	bool active;
	bool placed;
	short current_count;
	short original_count;
	bool enemy_visible;
	short prebattle_living_count;
	short current_in_combat_count;
	real current_strength_fraction;
	short highest_combat_status;
};

struct squad_iterator
{
	c_data_iterator<squad_datum> iterator;
	long index;
};

struct squad_actor_iterator
{
	long squad_index;
	long index;
	long next_index;
};

struct squad_group_squad_iterator
{
	squad_group_datum *cur_group;
	squad_group_datum *root_group;
	long squad_index;
	long next_squad_index;
	long last_squad_index;
};

struct squad_area_iterator
{
	short squad_index;
	short area_index;
	short next_area_index;
	short zone_index;
	short area_type_flags;
	bool vehicle_areas;
	byte unknownB;
	bool all_areas;
	orders_definition *orders;
};

/* ---------- prototypes */

void squad_create(long);
void squad_area_iterator_new(squad_area_iterator *, short, bool);
short squad_area_iterator_next(squad_area_iterator *iterator);
orders_definition *squad_get_orders(squad_datum *squad);
bool squad_valid_orders(squad_datum *squad);
void squadless_attach_actor(long actor_index);
void squadless_detach_actor(long actor_index);
void squad_attach_actor(long actor_index, short squad_index, bool has_previous_team);
void squad_detach_actor(long actor_index, bool died);
void squad_update_status(long squad_index);
bool squad_consider_major_upgrade(short squad_index, real upgrade_chance);
void squads_initialize(void);
void squads_dispose(void);
void squads_initialize_for_new_map(void);
void squads_dispose_from_old_map(void);
void squads_create_for_new_map(void);
void squads_update(void);
void squad_iterator_new(squad_iterator *iterator);
squad_datum *squad_iterator_next(squad_iterator *iterator);
void squad_actor_iterator_new(squad_actor_iterator *iterator, long squad_index);
actor_datum *squad_actor_iterator_next(squad_actor_iterator *iterator);
bool squad_runtime_within_structure_bsp(long, structure_bsp *);
short squad_get_runtime_structure_bsp_reference_index(long squad_index);
void squad_set_runtime_structure_bsp_reference_index(long squad_index, short bsp_index);
void squad_force_deactivate(long squad_index);
void squad_remove_vehicle(long squad_index, long vehicle_index);
void squad_group_squad_iterator_new(squad_group_squad_iterator *iterator, long squad_group_index);
squad_datum *squad_group_squad_iterator_next(squad_group_squad_iterator *iterator);
void squad_set_deaf(long squad_index, bool deaf);
void squad_set_blind(long squad_index, bool blind);
void squads_update_dirty_status(void);
void squad_load_in_squad(long child_squad_index, long parent_squad_index);
void squad_change_orders(long squad_index, short order_index, bool locked);
void hierarchical_set_orders(long squad_group_index, short order_index);
long squad_get_by_name(char const *squad_name);
long squad_get_by_name(scenario *scenario, char const *squad_name);
long squad_group_get_by_name(char const *squad_group_name);
long squad_group_get_by_name(scenario *scenario, char const *squad_group_name);

#ifdef DEBUG
void squad_debug_print_orders(long squad_index, short new_order_index);
void squad_group_debug_print_orders(long squad_group_index, short new_order_index);
#endif

/* ---------- globals */

extern s_data_array *squad_data;
extern s_data_array *squad_group_data;
extern c_static_flags<k_behavior_names_count> style_all;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct squad_group_iterator;
struct structure_bsp;

void squads_build_hierarchy(void);
void squad_new(squad_definition *squad_definition);
void squad_group_new(squad_group_definition *squad_group_definition);
short squad_placement_find_seat(long, short, short *);
long squad_placement_find_vehicle(short vehicle_palette_index, short seat_type, long vehicle_list, short *vehicle_seat_index);
void squads_test_activation(void);
void squad_update_activation_cluster_bit_vector(long, bool, long, unsigned long const *);
void squad_groups_test_activation(void);
void squad_group_test_activation(long squad_group_index);
void squad_groups_update_status(void);
void squad_group_update_status(long squad_group_index);
void squads_update_orders(void);
void squad_group_update_orders(long squad_group_index, long forced_order_index);
void squad_update_orders(long squad_index, long forced_order_index);
void squad_group_change_order(long squad_group_index, short order_index, bool locked);
void hierarchical_set_orders_helper(long squad_group_index, short order_index, bool root);
bool squad_group_valid_orders(squad_group_datum *squad_group);
orders_definition *squad_group_get_orders(squad_group_datum *squad_group);
void squad_stand_down(long);
void squad_control_actors(long);
bool squad_force_activate(long squad_index);
void squad_timer_expire(long);
bool squad_starting_within_structure_bsp(long squad_index, structure_bsp *structure_bsp);
void squads_unit_died(long);
void calculate_dynamic_areas(long squad_index, long order_index);
void squad_group_iterator_new(squad_group_iterator *iterator);
squad_group_datum *squad_group_iterator_next(squad_group_iterator *iterator);
void squad_group_add_group_child(long parent_index, long child_index);
void squad_group_add_leaf_child(long parent_index, long child_index);
void debug_print_orders(char *name, long old_order_index, long new_order_index);

#endif // __SQUADS_H__
