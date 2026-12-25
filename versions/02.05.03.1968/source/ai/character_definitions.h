#ifndef __CHARACTER_DEFINITIONS_H__
#define __CHARACTER_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	_character_general_swarm_bit = 0,
	_character_general_flying_bit,
	_character_general_dual_wields_bit,
	_character_general_gravemind_bit,
	k_character_general_flags_count
};

enum
{
	_character_perception_see_in_darkness_bit = 0,
	k_character_perception_flags_count
};

enum
{
	_character_movement_allow_movement_danger_crouching_bit = 0,
	_character_movement_disallow_sidestep_bit,
	_character_movement_combat_near_friends_bit,
	_character_movement_path_segment_hop_bit,
	_character_movement_perch_bit,
	_character_movement_has_flying_mode_bit,
	_character_movement_disallow_crouch_bit,
	k_character_movement_flags_count
};

enum
{
	_movement_hint_vault_step_bit = 0,
	_movement_hint_vault_crouch_bit,
	_movement_hint_mount_step_bit = 5,
	_movement_hint_mount_crouch_bit,
	_movement_hint_mount_stand_bit,
	_movement_hint_hoist_step_bit = 10,
	_movement_hint_hoist_crouch_bit,
	_movement_hint_hoist_stand_bit
};

enum
{
	_character_jump_none = 0,
	_character_jump_down,
	_character_jump_step,
	_character_jump_crouch,
	_character_jump_stand,
	_character_jump_storey,
	_character_jump_tower,
	_character_jump_infinite,
	k_character_jump_count
};

enum
{
	_character_engage_perch_bit = 0,
	_character_engage_fight_constant_movement_bit,
	_character_engage_flight_fight_constant_movement_bit,
	k_character_engage_flags_count
};

enum
{
	_character_search_crouch_on_investigate_bit = 0,
	_character_search_walk_on_pursuit_bit,
	k_character_search_flags_count
};

enum
{
	_character_charge_offhand_melee_bit = 0,
	_character_charge_berserk_when_charge_bit,
	k_character_charge_flags_count
};

enum
{
	_character_boarding_airborne_bit = 0,
	k_character_boarding_flags_count
};

enum
{
	_character_weapon_burst_inhibits_movement_bit = 0,
	_character_weapon_crouch_to_shoot_bit,
	_character_weapon_use_extended_safe_to_save_range_bit,
	k_character_weapon_flags_count
};

enum
{
	_actor_special_fire_mode_none = 0,
	_actor_special_fire_mode_overcharge,
	_actor_special_fire_mode_secondary,
	NUMBER_OF_ACTOR_SPECIAL_FIRE_MODES
};

enum
{
	_actor_special_fire_situation_never = 0,
	_actor_special_fire_situation_enemy_visible,
	_actor_special_fire_situation_enemy_out_of_sight,
	_actor_special_fire_situation_strafing,
	NUMBER_OF_ACTOR_SPECIAL_FIRE_SITUATIONS
};

enum
{
	_character_vehicle_passengers_adopt_original_squad_bit = 0
};

/* ---------- macros */

#define character_definition_get(index) ((struct character_definition *)tag_get(CHARACTER_DEFINITION_TAG, index))

/* ---------- types */

struct character_variant
{
	string_id variant_name;
	short variant_index;
	short pad0;
	string_id dialogue_variant;
};

struct character_general_properties
{
	unsigned long flags;
	short type;
	short pad6;
	byte unknown8[0x64];
	real scariness;
};

struct character_vitality_properties
{
	unsigned long flags;
	real body_vitality;
	real shield_vitality;
	byte unknownC[0x34];
	real runtime_current_damage_decay_rate;
	real runtime_current_damage_decay_delay;
	byte unknown48[0x8];
	real runtime_recent_damage_decay_rate;
	real runtime_recent_damage_decay_delay;
	byte unknown58[0x8];
	real ai_stun_threshold;
	real ai_stun_time_min;
	real ai_stun_time_max;
};

struct character_perception_properties
{
	unsigned long flags;
	real maximum_vision_distance;
	real central_vision_angle;
	real maximum_vision_angle;
	unsigned long unused;
	real peripheral_vision_angle;
	real peripheral_distance;
	unsigned long unused4;
	real_vector3d gun_offset_stand;
	real_vector3d gun_offset_crouch;
	real hearing_distance;
	real notice_projectile_chance;
	real notice_vehicle_chance;
	unsigned long unused2[2];
	real combat_awareness_time;
	real guard_awareness_time;
	real non_combat_awareness_time;
	real runtime_awareness_delta_combat;
	real runtime_awareness_delta_guard;
	real runtime_awareness_delta_non_combat;
};

struct character_look_properties
{
	real_euler_angles2d maximum_aiming_deviation;
	real_euler_angles2d maximum_looking_deviation;
	real_euler_angles2d runtime_maximum_aiming_deviation_cosine;
	real_euler_angles2d runtime_maximum_looking_deviation_cosine;
	real noncombat_looking_delta_angles[2];
	real combat_looking_delta_angles[2];
	real noncombat_looking_times[2];
	real noncombat_aiming_times[2];
	real combat_looking_times[2];
	real combat_aiming_times[2];
};

struct character_movement_properties
{
	unsigned long flags;
	real pathfinding_radius;
	byte unknown8[0x18];
	real grenade_dive_chance;
};

struct character_engage_properties
{
	unsigned long flags;
	byte unknown4[0x10];
	real crouch_danger_threshold;
	real stand_danger_threshold;
};

struct character_evasion_properties
{
	unsigned long flags;
	real evasion_danger_threshold_attacking;
	real evasion_delay_timer;
	byte unknownC[0x4];
	real evasion_chance;
};

struct character_cover_properties
{
	unsigned long flags;
	real hide_time_lower_bound;
	real hide_time_upper_bound;
	real hide_target_not_visible_time;
	real cover_vitality_threshold;
	real shield_fraction_hide;
	real cover_check_delay;
	real shield_fraction_emerge_attack;
	real cover_danger_threshold;
	real cover_danger_upper_threshold;
	real cover_chance_lower_bound;
	real cover_chance_upper_bound;
	byte unknown30[0x18];
};

struct character_search_properties
{
	unsigned long flags;
	byte unknown4[0x18];
	real search_time_lower_bound;
	real search_time_upper_bound;
	byte unknown24[0x18];
	real uncover_distance_min;
	real uncover_distance_max;
};

struct character_presearch_properties
{
	unsigned long flags;
	byte unknown4[0x18];
	real min_presearch_time;
	real max_presearch_time;
	real min_certainty_radius;
	real max_uncover_distance;
};

struct actor_burst_geometry
{
	real burst_origin_radius;
	real burst_origin_angle;
	real burst_return_length_lower_bound;
	real burst_return_length_upper_bound;
	real burst_return_angle;
	real burst_duration_lower_bound;
	real burst_duration_upper_bound;
	real burst_separation_lower_bound;
	real burst_separation_upper_bound;
	real burst_maximum_angular_velocity;
	unsigned long unused;
};

struct actor_firing_pattern
{
	real burst_duration_modifier;
	real burst_separation_modifier;
	real rate_of_fire_modifier;
	real error_angle_modifier;
	unsigned long unused[2];
};

struct character_weapon_properties
{
	unsigned long flags;
	tag_reference weapon;
	real maximum_firing_range;
	real rate_of_fire;
	real projectile_error_angle;
	real first_burst_delay_lower_bound;
	real first_burst_delay_upper_bound;
	real surprise_delay_time;
	real surprise_wildfire_time;
	real death_wildfire_chance;
	real death_wildfire_time;
	real normal_combat_range_lower_bound;
	real normal_combat_range_upper_bound;
	real_vector3d gun_offset_stand;
	real_vector3d gun_offset_crouch;
	real target_track_fraction;
	real target_lead_fraction;
	real weapon_damage_modifier;
	real damage_per_second;
	actor_burst_geometry burst_geometry;
	real special_damage_modifier;
	real special_projectile_error;
	real weapon_super_ballistic_range;
	real weapon_bombardment_range;
	short special_fire_mode;
	short special_fire_situation;
	real special_fire_chance;
	real special_fire_delay;
	byte unknownB0[0x18];
	real weapon_loaded_lower_bound;
	real weapon_loaded_upper_bound;
	short weapon_ammo_lower_bound;
	short weapon_ammo_upper_bound;
};

struct character_grenade_properties
{
	unsigned long flags;
	short grenade_type;
	short trajectory_type;
	short stimulus_type;
	short minimum_enemy_count;
	real enemy_radius;
	real grenade_unused;
	real grenade_maximum_velocity;
	real grenade_range_lower_bound;
	real grenade_range_upper_bound;
	real collateral_damage_radius;
	real throw_grenade_chance;
	real throw_grenade_delay;
	real encounter_grenade_timeout;
	unsigned long unused[4];
	short grenades_lower_bound;
	short grenades_upper_bound;
	real dont_drop_grenades_chance;
};

struct character_definition
{
	unsigned long flags;
	byte unknown4[0x18];
	tag_reference parent_reference;
	tag_reference unit_reference;
	tag_reference style_reference;
	tag_reference creature_reference;
	tag_reference major_character_reference;
	string_id variant_name;
	byte unknown70[0x4C];
	tag_block general;
	tag_block unknownC8;
	tag_block vitality;
	tag_block perception;
	tag_block unknownEC;
	tag_block look;
	tag_block movement;
	tag_block engage;
	tag_block evasion;
	tag_block cover;
	tag_block search;
	tag_block presearch;
	tag_block weapon;
	byte unknown158[0x18];
	tag_block grenades;
};

/* ---------- prototypes/CHARACTER_DEFINITIONS.CPP */

character_general_properties *character_definition_general_properties_get(long character_definition_index);
character_vitality_properties *character_definition_vitality_properties_get(long character_definition_index);
character_perception_properties *character_definition_perception_properties_get(long character_definition_index);
character_movement_properties *character_definition_movement_properties_get(long character_definition_index);
character_engage_properties *character_definition_engage_properties_get(long actor_index, long character_definition_index);
character_evasion_properties *character_definition_evasion_properties_get(long actor_index, long character_definition_index);
character_cover_properties *character_definition_cover_properties_get(long actor_index, long character_definition_index);
character_search_properties *character_definition_search_properties_get(long actor_index, long character_definition_index);
character_presearch_properties *character_definition_presearch_properties_get(long actor_index, long character_definition_index);
character_look_properties *character_definition_look_properties_get(long character_definition_index);
character_weapon_properties *actor_weapon_properties_get(long actor_index);
character_weapon_properties *character_weapon_properties_get(long actor_index, long weapon_definition_index);
character_grenade_properties *actor_grenade_properties_get(long actor_index);
character_grenade_properties *character_grenade_properties_get(long character_definition_index, short type);

#endif // __CHARACTER_DEFINITIONS_H__
