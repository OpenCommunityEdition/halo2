#ifndef __MODEL_DEFINITIONS_H__
#define __MODEL_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "game/materials.h"
#include "math/real_math.h"
#include "memory/static_arrays.h"
#include "models/render_model_definitions.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	MODEL_ROOT_NODE_INDEX = 0,
	MAXIMUM_PERMUTATIONS_PER_MODEL_REGION = 32,
	k_maximum_variants_per_model = 64
};

enum e_model_state
{
	_model_state_default = 0,
	_model_state_minor_damage,
	_model_state_medium_damage,
	_model_state_major_damage,
	_model_state_destroyed,
	_model_state_blurred,
	_model_state_very_blurred,
	_model_state_shield_active,
	_model_state_shield_inactive,
	k_number_of_model_states
};

enum e_model_state_property_flags
{
	_model_state_property_blurred_bit = 0,
	_model_state_property_very_blurred_bit,
	_model_state_property_shield_inactive_bit,
	k_number_of_model_state_property_flags
};

enum
{
	_model_active_camo_always_on_bit = 0,
	_model_active_camo_always_merge_bit,
	_model_active_camo_never_merge_bit,
	k_number_of_model_flags
};

enum
{
	_model_target_lock_on_human_bit = 0,
	_model_target_lock_on_plasma_bit,
	_model_target_headshot_bit,
	_model_target_vulnerable_bit,
	k_number_of_model_target_lock_on_flags
};

enum
{
	_model_permutation_cannot_be_chosen_randomly_bit = 0,
	k_number_of_model_permutation_flags
};

enum
{
	_damage_section_cosmetic_damage_bit = 0,
	_damage_section_takes_full_damage_when_parent_dies_bit,
	_damage_section_cannot_die_with_riders_bit,
	_damage_section_takes_full_damage_when_parent_destroyed_bit,
	_damage_section_restored_on_resurrection_bit,
	_damage_section_unused5_bit,
	_damage_section_unused6_bit,
	_damage_section_headshottable_bit,
	_damage_section_ignores_shield_bit,
	k_number_of_damage_section_flags
};

/* s_instantaneous_damage_response.response_flags */
enum
{
	_damage_response_forces_object_to_die_bit = 0,
	_damage_response_inhibits_melee_attack_bit,
	_damage_response_inhibits_ranged_attack_bit,
	_damage_response_inhibits_walking_bit,
	_damage_response_forces_drop_weapon_bit,
	k_damage_response_flag_count
};

/* ---------- macros */

#define model_definition_get(index) ((struct s_model_definition *)tag_get(MODEL_DEFINITION_TAG, index))

/* ---------- types */

struct s_model_level_of_detail
{
	real disappear_distance;
	real begin_fade_distance;
	byte unused08[4];
	real cutoff_distances[NUMBER_OF_GEOMETRY_DETAIL_LEVELS];
	word shadow_fade_distance;
	word pad26;
};

struct s_model_damage_info
{
	unsigned long flags;                          /* _damage_resistance_... */
	string_id global_indirect_material_name;
	real maximum_body_vitality;
	real body_system_shock;
	real friendly_damage_resistance;
	tag_reference localized_damage_effect;
	real area_damage_effect_threshold;
	tag_reference area_damage_effect;
	real body_damaged_effect_threshold;
	tag_reference body_damaged_effect;
	tag_reference body_depleted_effect;
	real body_destroyed_threshold;
	tag_reference body_destroyed_effect;
	real maximum_shield_vitality;
	string_id global_shield_material_name;
	real minimum_shield_stun_damage;
	real shield_stun_time;
	real shield_recharge_time;
	real shield_damaged_effect_threshold;
	tag_reference shield_damaged_effect;
	tag_reference shield_depleted_effect;
	tag_reference shield_recharging_effect;
	tag_block damage_sections;                    /* s_model_damage_section */
	tag_block nodes;                              /* damage_node */
	s_global_material_index runtime_global_shield_material_index;
	s_global_material_index runtime_global_indirect_material_index;
	real runtime_shield_recharge_velocity;
};

struct s_model_damage_section
{
	string_id name;
	unsigned long flags;
	real vitality;
	tag_block instantaneous_responses;            /* s_instantaneous_damage_response */
	tag_block unused18;
	tag_block unused24;
};

struct s_region_transition
{
	string_id region_name;
	short new_state;
	short runtime_region_index;
};

struct s_instantaneous_damage_response
{
	word damage_response_type;
	word pad;
	unsigned long response_flags;
	real damage_threshold;
	tag_reference transition_effect;
	s_region_transition transition_region_swap;
	string_id transition_effect_marker_name;
};

struct s_model_definition
{
	tag_reference render_model;
	tag_reference collision_model;
	tag_reference animation_graph;
	tag_reference physics;
	tag_reference physics_model;
	s_model_level_of_detail level_of_detail;
	tag_block variants;
	tag_block materials;
	tag_block damage_info;                        /* s_model_damage_info */
	tag_block old_damage_info;                    /* damage_resistance */
	tag_block targets;
	tag_block runtime_regions;
	tag_block runtime_nodes;
	unsigned long runtime_node_list_checksum;
	tag_block model_object_data;
	tag_reference default_dialogue;
	tag_reference unused94;
	unsigned long flags;
	string_id default_dialogue_sound_effect_id;
	c_static_flags<MAXIMUM_NODES_PER_MODEL> render_only_node_flags;
	c_static_flags<MAXIMUM_NODES_PER_MODEL> sections_requiring_render_only_nodes;
	unsigned long private_flags;
	tag_block scenario_load_parameters;
	tag_reference hologram_shader;
	string_id hologram_control_function;
};

struct s_model_variant
{
	string_id name;
	char runtime_variant_region_indices[MAXIMUM_REGIONS_PER_MODEL];
	tag_block regions;
	tag_block objects;
	byte unused24[8];
	string_id dialogue_sound_effect_id;
	tag_reference dialogue;
};

struct s_model_variant_region
{
	string_id region_name;
	char runtime_region_index;
	byte flags;
	short parent_variant_index;
	tag_block permutations;
	short sort_offset;
	short pad12;
};

struct s_model_variant_permutation
{
	string_id permutation_name;
	char runtime_permutation_index;
	byte flags;
	short pad06;
	real probability;
	tag_block states;
	byte unused14[12];
};

struct s_model_variant_state
{
	string_id permutation_name;
	char runtime_permutation_index;
	byte state_property_flags;
	word state;
	tag_reference looping_effect;
	string_id looping_effect_marker_name;
	real initial_probability;
};

struct s_model_variant_object
{
	string_id parent_marker_name;
	string_id child_marker_name;
	tag_reference child_object;
};

struct s_model_material
{
	string_id name;
	word unused_flags;
	short damage_section_index;
	short runtime_collision_material_index;
	short runtime_damage_material_index;
	string_id global_material_name;
	s_global_material_index runtime_material_type;
};

struct s_model_target_lock_on_data
{
	unsigned long flags;
	real lock_on_distance;
};

struct s_model_target
{
	string_id marker_name;
	real size;
	real cone_angle;
	short damage_section_index;
	short variant_index;
	real targeting_relevance;
	s_model_target_lock_on_data lock_on_data;
};

struct s_model_region
{
	string_id name;
	char collision_region_index;
	char physics_region_index;
	short pad06;
	tag_block permutations;
};

struct s_model_permutation
{
	string_id name;
	byte flags;
	char collision_permutation_index;
	char physics_permutation_index;
	byte pad07;
};

struct s_model_node
{
	string_id name;
	short parent_node_index;
	short first_child_node_index;
	short next_sibling_node_index;
	short pad0a;
	real_point3d default_translation;
	real_quaternion default_rotation;
	real_matrix4x3 default_inverse_matrix;
};

struct s_model_object_data
{
	short bounding_sphere_type;
	short pad02;
	real_point3d bounding_sphere_offset;
	real bounding_sphere_radius;
};

/* ---------- globals */

extern char const *global_model_state_names[k_number_of_model_states];

#endif // __MODEL_DEFINITIONS_H__
