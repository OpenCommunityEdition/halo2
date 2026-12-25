#ifndef __OBJECTS_H__
#define __OBJECTS_H__
#pragma once

#include "tag_files/string_ids.h"
#include "cseries/cseries.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "memory/static_arrays.h"
#include "objects/damage_owner.h"
#include "objects/object_types.h"
#include "saved_games/player_profile.h"
#include "scenario/scenario.h"

/* ---------- constants */

#define OBJECTS_H "..\\..\\source\\objects\\objects.h"

enum
{
	k_maximum_objects_per_map = 2048,
	NUMBER_OF_OBJECT_CHANGE_COLORS = 4
};

enum
{
	_object_header_active_bit = 0,
	_object_header_awake_bit,
	_object_header_requires_motion_bit,
	_object_header_post_update_bit,
	_object_header_being_deleted_bit,
	_object_header_do_not_update_bit,
	_object_header_connected_to_map_bit,
	_object_header_child_bit
};

enum
{
	_object_mask_biped = FLAG(_object_type_biped),
	_object_mask_vehicle = FLAG(_object_type_vehicle),
	_object_mask_weapon = FLAG(_object_type_weapon),
	_object_mask_equipment = FLAG(_object_type_equipment),
	_object_mask_garbage = FLAG(_object_type_garbage),
	_object_mask_scenery = FLAG(_object_type_scenery),
	_object_mask_machine = FLAG(_object_type_machine),
	_object_mask_control = FLAG(_object_type_control),
	_object_mask_light_fixture = FLAG(_object_type_light_fixture),
	_object_mask_sound_scenery = FLAG(_object_type_sound_scenery),
	_object_mask_crate = FLAG(_object_type_crate),
	_object_mask_creature = FLAG(_object_type_creature),
	_object_mask_projectile = FLAG(_object_type_projectile),

	_object_mask_unit = _object_mask_biped | _object_mask_vehicle,
	_object_mask_item = _object_mask_weapon | _object_mask_equipment | _object_mask_garbage,
	_object_mask_device = _object_mask_machine | _object_mask_control | _object_mask_light_fixture,
	_object_mask_physically_simulated = _object_mask_unit | _object_mask_machine | _object_mask_crate | _object_mask_creature,
	_object_mask_cannot_interpolate = _object_mask_projectile | _object_mask_scenery | _object_mask_device | _object_mask_sound_scenery,
	_object_mask_all = NONE
};

enum e_object_data_flags
{
	_object_hidden_bit = 0,
	_object_always_active_bit,
	_object_partially_under_media_bit,
	_object_wholly_under_media_bit,
	_object_has_attached_lights_bit,
	_object_has_attached_looping_sounds_bit,
	_object_has_unattached_lights_bit,
	_object_in_limbo_bit,
	_object_connected_to_map_bit,
	_object_uses_collidable_list_bit,
	_object_mirrored_bit,
	_object_dynamic_lighting_recompute_bit,
	_object_static_lighting_recompute_bit,
	_object_static_lighting_raycast_sideways_bit,
	_object_garbage_bit,
	_object_cannot_be_garbage_bit,
	_object_shadowless_bit,
	_object_deleted_when_deactivated_bit,
	_object_outside_of_map_bit,
	_object_cinematic_lod_bit,
	_object_cinematic_collision_bit,
	_object_cinematic_visibility_bit,
	_object_static_pathfinding_bit,
	_object_dynamic_pathfinding_disabled_bit,
	_object_uses_cinematic_lighting_bit,
	_object_has_override_bit,
	_object_created_with_parent_bit,
	_object_reconnect_to_map_bit,
	_object_ever_referenced_by_hs_bit = 28,
	_object_orientations_frozen_bit = 29,
	_object_render_only_orientations_needed_bit,
	k_object_data_flags_count
};

enum e_object_physics_flags
{
	_object_allocated_havok_component_bit = 0,
	_object_was_in_local_physics_bit,
	_object_in_local_physics_bit,
	_object_is_early_mover_bit,
	_object_dynamic_simulation_disabled_bit = 5,
	_object_connected_to_physics_bit,
	_object_disable_physics_bit,
	_object_at_rest_bit,
	_object_has_scripted_function_variables_bit,
	_object_physics_phantom_power_on_bit,
	_object_collision_damage_pending_bit,
	_object_has_havok_shape_phantoms_bit,
	k_object_physics_flags_count
};

enum e_object_damage_flags
{
	_object_passed_body_damage_threshold_bit = 0,
	_object_passed_shield_damage_threshold_bit,
	_object_dead_bit,
	_object_shield_depleted_bit,
	_object_shield_over_charging_bit,
	_object_die_act_of_god_bit,
	_object_die_act_of_god_silent_bit,
	_object_cannot_take_damage_bit,
	_object_body_charging_bit,
	_object_shield_charging_bit,
	_object_die_act_of_god_no_statistics_bit,
	_object_shield_damage_scripted_bit,
	_object_hanging_on_to_life_bit,
	_object_die_from_no_riders_bit,
	_object_cannot_die_from_damage_bit,
	k_object_damage_flags_count
};

enum e_object_inhibited_flags
{
	_object_melee_attack_inhibited_bit = 0,
	_object_ranged_attack_inhibited_bit,
	_object_walking_inhibited_bit,
	_object_hold_weapon_inhibited_bit,
	k_object_inhibited_flags_count
};

enum e_object_ai_flags
{
	_object_ai_investigated_bit = 0,
	_object_ai_perceived_bit,
	k_object_ai_flags_count
};

enum e_object_simulation_flags
{
	_object_simulation_requires_interpolation_bit = 0,
	k_object_simulation_flags_count
};

enum e_object_bsp_placement_policy
{
	_object_bsp_placement_policy_always = 0,
	_object_bsp_placement_policy_only_on_origin_bsp,
	_object_bsp_placement_policy_manual_bsp_flags,
	k_number_of_object_bsp_placement_policies,
	_object_bsp_placement_policy_never = NONE
};
typedef c_enum<e_object_bsp_placement_policy, char, _object_bsp_placement_policy_never, k_number_of_object_bsp_placement_policies> c_object_bsp_placement_policy;

/* object_placement_data.flags */
enum
{
	_new_object_mirrored_bit = 0,
	_new_object_disable_automatic_deletion_bit,
	_new_object_disable_automatic_deletion_outside_map_bit,
	_new_object_at_rest_bit,
	_new_object_exact_placement_bit,
	_new_object_in_local_physics_bit
};

/* s_object_attachment.attachment_type */
enum
{
	_object_attachment_type_light = 0,
	_object_attachment_type_looping_sound,
	_object_attachment_type_effect,
	_object_attachment_type_contrail,
	_object_attachment_type_render_simple = 5
};

enum
{
	MAXIMUM_MARKERS_PER_OBJECT = 64
};

/* For objects_in_sphere. */
enum
{
	_object_class_collideable = 0,
	_object_class_noncollideable = 1
};

enum e_object_source
{
	_object_source_none = -1,
	_object_source_structure_object = 0,
	_object_source_editor,
	_object_source_dynamic,
	_object_source_legacy
};

/* ---------- forward declarations */

enum e_ai_sound_volume;
enum e_sound_type;
enum string_id;
class c_animation_manager;
struct cluster_partition;
struct object_marker;
struct object_region_information;
struct real_matrix4x3;
struct real_orientation;
struct render_lighting;
struct render_model_definition;
struct s_animation_key_event;
struct s_scenario_object;
struct s_scenario_object_permutation;
struct tag_block;

/* ---------- types */

union real_vector3d;

struct objects_information
{
	short object_count;
	short free_object_count;
	short active_object_count;
	short active_garbage_count;
	real used_memory;
	real contiguous_free_memory;
};

class c_object_identifier
{
public:
	c_object_identifier()
	{
	}

	~c_object_identifier()
	{
	}

	void create_dynamic(e_object_type type);
	void create_from_scenario(e_object_type type, long unique_id);
	void create_from_structure(e_object_type type, short origin_bsp_index, long unique_id);
	void clear();
	void clear_for_deletion();
	bool is_equal(c_object_identifier const *other) const;
	s_scenario_object *find_scenario_object(long *out_scenario_object_index) const;
	long find_object_index() const;

	bool is_scenario_object() const
	{
		return TEST_MASK(FLAG(get_source()), FLAG(_object_source_structure_object) | FLAG(_object_source_editor));
	}

	e_object_type get_type() const
	{
		return (e_object_type)m_type;
	}

	e_object_source get_source() const
	{
		return (e_object_source)m_source;
	}

	short get_origin_bsp() const
	{
		return m_origin_bsp_index;
	}

private:
	long m_unique_id;
	short m_origin_bsp_index;
	char m_type;
	char m_source;
};

struct object_header_block_reference
{
	short size;
	short offset;
};

/* An element of _object_datum.attachments. */
struct s_object_attachment
{
	char attachment_type;
	long attachment_index;
};

/* What follows the definition index in every object. */
struct _object_datum
{
	c_flags_no_init<e_object_data_flags, unsigned long, k_object_data_flags_count> flags;
	long magic_number;
	long next_object_index;
	long first_child_object_index;
	long parent_object_index;
	char parent_node_index;
	c_flags_no_init<e_object_inhibited_flags, byte, k_object_inhibited_flags_count> inhibited_flags;
	short scenario_datum_index;
	long next_garbage_object_index;
	long recycling_time;
	s_emblem_info emblem_info;
	location location;
	real_point3d bounding_sphere_center;
	real_point3d attached_bounds_center;
	real bounding_sphere_radius;
	long first_cluster_reference_index;
	real_point3d relative_position;
	real_vector3d forward;
	real_vector3d up;
	real_vector3d translational_velocity;
	real_vector3d angular_velocity;
	real scale;
	c_object_identifier object_identifier;
	short name_index;
	char structure_bsp_index;
	char multiplayer_spawn_monitor_index;
	c_object_bsp_placement_policy bsp_placement_policy;
	char model_variant_index;
	c_flags_no_init<e_object_ai_flags, byte, k_object_ai_flags_count> ai_flags;
	byte prevent_animation_cache_access_ticks;
	long havok_component_index;
	long local_physics_space_object_index;
	long last_motion_time;
	c_flags_no_init<e_object_physics_flags, word, k_object_physics_flags_count> physics_flags;
	short owner_team_index;
	long owner_player_index;
	long owner_object_index;
	long cached_render_state_index;
	short structure_bsp_fake_lightprobe_block_index;
	long simulation_entity_index;
	c_flags_no_init<e_object_simulation_flags, byte, k_object_simulation_flags_count> simulation_flags;
	long first_widget_index;
	word destroyed_constraints;
	word loosened_constraints;
	real maximum_body_vitality;
	real maximum_shield_vitality;
	real body_vitality;
	real shield_vitality;
	real current_shield_damage;
	real current_body_damage;
	real recent_shield_damage;
	real recent_body_damage;
	short shield_stun_ticks;
	short body_stun_ticks;
	char shield_damage_decay_timer;
	char body_damage_decay_timer;
	c_flags_no_init<e_object_damage_flags, word, k_object_damage_flags_count> damage_flags;
	object_header_block_reference original_node_orientations;
	object_header_block_reference node_orientations;
	object_header_block_reference node_matrices;
	object_header_block_reference region_information;
	object_header_block_reference attachments;
	object_header_block_reference damage_sections;
	object_header_block_reference change_colors;
	object_header_block_reference animation_manager;
};

struct object_datum
{
	long definition_index;
	_object_datum object;
};

struct object_header_datum
{
	short identifier;
	byte flags;
	byte type;
	short cluster_index;
	short data_size;
	object_datum *datum;
};

struct object_placement_data
{
	long definition_index;
	c_object_identifier object_identifier;
	string_id variant_name;
	long scenario_datum_index;
	c_object_bsp_placement_policy bsp_placement_policy;
	char pad1[3]; /* a character array: it gives the functions that place objects their security cookie */
	unsigned long flags;
	real_point3d position;
	real_vector3d forward;
	real_vector3d up;
	real_vector3d translational_velocity;
	real_vector3d angular_velocity;
	real scale;
	long creator_player_index;
	long creator_object_index;
	long creator_team_index;
	s_damage_owner damage_owner;
	unsigned long change_color_override_mask;
	real_rgb_color change_color_overrides[NUMBER_OF_OBJECT_CHANGE_COLORS];
	s_emblem_info emblem_info;
	long disabled_regions;
	word destroyed_constraints;
	word loosened_constraints;
	short ai_state_type;
	short ai_state_size;
	bool location_valid;
	location location;
};

/* What the cluster partitions store of each object. */
struct s_object_cluster_payload
{
	short object_type;
	word object_collision_cull_flags;
	real_point3d bounding_sphere_center;
	real bounding_sphere_radius;
};

struct object_cluster_iterator
{
	cluster_partition *cluster_partition;
	long reference_index;
};

struct s_object_iterator
{
	unsigned long type_mask;
	unsigned char header_mask;
	short absolute_index;
	long index;
	unsigned long signature;
};

struct object_damage_section
{
	word response_flags;
	byte current_damage;
	word timed_response_index : 3;
	word timed_response_timer : 13;
	short damage_section_recharge_ticks;
};

/* ---------- macros */

#ifndef DEBUG
#define object_get_and_verify_type(object_index, valid_type_flags) (DATUM_GET(object_header_data, object_index, object_header_datum)->datum)
#define object_header_block_get(object_index, reference) ((void *)((byte *)object_get(object_index) + (reference)->offset))
#define OBJECT_HEADER_BLOCK_GET(object_index, object, reference) ((void *)((byte *)(object) + (reference)->offset))
#define OBJECT_HEADER_BLOCK_GET_WITH_COUNT(object_index, object, reference, element_size, element_count) (*(element_count) = (reference)->size / (element_size), OBJECT_HEADER_BLOCK_GET(object_index, object, reference))
#else
#define OBJECT_HEADER_BLOCK_GET(object_index, object, reference) object_header_block_get(object_index, reference)
#define OBJECT_HEADER_BLOCK_GET_WITH_COUNT(object_index, object, reference, element_size, element_count) object_header_block_get_with_count(object_index, reference, element_size, element_count)
#endif

#define object_get(index) ((object_datum *)object_get_and_verify_type(index, _object_mask_all))

#define object_try_and_get(index) ((object_datum *)object_try_and_get_and_verify_type(index, _object_mask_all))

#define object_header_get(index) (DATUM_GET(object_header_data, index, object_header_datum))

/* ---------- prototypes */

void objects_initialize(void);
void objects_dispose(void);
void objects_initialize_for_new_map(void);
void objects_dispose_from_old_map(void);
void objects_initialize_for_new_structure_bsp(void);
void objects_dispose_from_old_structure_bsp(void);
void objects_update(void);
void object_deactivate(long object_index);
void object_reset(long object_index);
void object_delete_immediately(long object_index);
bool objects_can_connect_to_map(void);
short object_get_first_cluster(object_cluster_iterator *iterator, long object_index);
short object_get_next_cluster(object_cluster_iterator *iterator, long object_index);
string_id object_get_attachment_marker_name(long object_index, short attachment_index);
real_matrix4x3 *object_get_world_matrix(long object_index, real_matrix4x3 *matrix);
void object_reset_interpolation(long object_index);
void object_offset_interpolation(long object_index, real_vector3d *offset);
void object_set_region_permutation_direct(long object_index, string_id region_name, string_id permutation_name);
long object_get_variant_index(long object_index);
long object_lookup_variant_index_from_name(long object_index, string_id variant_name);
void object_set_model_state(long, long, long);
bool object_get_function_value(long object_index, short function_index, real *value_reference);
bool object_owns_object(long potential_owner_object_index, long potential_owned_object_index);
short objects_in_clusters_by_indices(unsigned long class_flags, short cluster_count, short const *cluster_indices, short maximum_object_count, long *object_indices);
long object_new_by_name(short name_index, bool displace_previous_object);
void object_set_object_index_for_name_index(short name_index, long object_index);
bool object_visible_to_any_player(long object_index);
void garbage_collect_now(void);
void garbage_collect_unsafe(void);
void object_definition_predict(long definition_index);
void object_cinematic_lod(long object_index, bool beautiful);
void object_cinematic_collision(long object_index, bool beautiful);
bool object_is_or_contains_player(long object_index);
void object_render_debug(long object_index);
long object_new_from_scenario(short, long, s_scenario_object *, tag_block *);
void objects_memory_compact(void);
void objects_garbage_collection(void);
long find_objects_from_point_vector(real_point3d const *position, real_vector3d const *direction, bool (*add_object_function)(long, void *), void *custom_data, long maximum_object_count, long *object_indices);
void objects_dump_memory(void);
void objects_information_get(objects_information *information);
long object_count(long object_type_flags, long object_header_flags);
long object_index_from_name_index(short name_index);
real_matrix4x3 *object_get_node_matrix(long object_index, short node_index);
short objects_in_sphere(unsigned long class_flags, unsigned long type_flags, location const *location, real_point3d const *center, real radius, long *object_indices, short maximum_count);
real_matrix4x3 *object_get_node_matrices(long object_index);
bool object_header_block_allocate(long object_index, short block_reference_offset, short size);
long object_get_ultimate_parent(long object_index);
real_point3d *object_get_origin(long object_index, real_point3d *origin);
void object_get_orientation(long object_index, real_vector3d *forward, real_vector3d *up);
void object_get_velocities(long object_index, real_vector3d *translational_velocity, real_vector3d *angular_velocity);
void object_set_velocities(long object_index, real_vector3d const *translational_velocity, real_vector3d const *angular_velocity);
void object_destroy(long object_index);
short object_get_markers_by_string_id(long object_index, string_id name, object_marker *markers, short maximum_marker_count);
void object_start_interpolation(long object_index, short frame_count);
void object_set_position(long object_index, real_point3d const *position, real_vector3d const *forward, real_vector3d const *up);
void object_attach_to_node(long parent_object_index, long child_object_index, short parent_node_index);
inline e_object_type object_get_type(long object_index);
void *object_try_and_get_and_verify_type(long object_index, unsigned long valid_type_flags);
void object_compute_node_matrices(long object_index);
void object_iterator_begin(s_object_iterator *iterator, unsigned long type_mask, unsigned char header_mask);
object_datum *object_iterator_next(s_object_iterator *iterator);
long object_impulse_sound_new(long object_index, long definition_index, short node_index, real_point3d const *position, real_vector3d const *forward, real scale);
void object_placement_data_new(object_placement_data *data, long definition_index, long owner_object_index);
long object_new(object_placement_data *data);
void object_attach_to_marker(long parent_object_index, string_id parent_marker_name, long child_object_index, string_id child_marker_name);
void object_detach(long object_index);
void object_set_scale(long object_index, real scale, short interpolation_time);
void object_marker_begin(void);
void object_marker_end(void);
void object_set_hidden(long object_index, bool hidden);
void object_set_in_limbo(long object_index, bool in_limbo);
void object_activate(long object_index);
void object_set_garbage(long object_index, bool garbage);
void object_align_marker_to_matrix(object_datum *object, object_marker const *child_marker, real_matrix4x3 const *destination_matrix);
location *object_get_location(long object_index, location *location);
void object_delete(long object_index);
bool object_force_inside_bsp(long object_index, real_point3d const *known_good_point);
inline void object_get_bounding_sphere(long object_index, real_point3d *center, real *radius);
long cluster_get_first_collideable_object(long *reference_index, long cluster_reference);
long cluster_get_next_collideable_object(long *reference_index);
long cluster_get_first_noncollideable_object(long *reference_index, long cluster_reference);
long cluster_get_next_noncollideable_object(long *reference_index);

#ifdef DEBUG
void *object_get_and_verify_type(long object_index, unsigned long valid_type_flags);
void *object_header_block_get(long object_index, object_header_block_reference const *reference);
void *object_header_block_get_with_count(long object_index, object_header_block_reference const *reference, unsigned int element_size, long *element_count);
#endif

/* ---------- classes */

template<typename t_type>
class c_object_iterator
{
public:
	void begin(unsigned long type_mask, unsigned char header_mask)
	{
		object_iterator_begin(&m_iterator, type_mask, header_mask);
	}

	bool next()
	{
		m_datum = (t_type *)object_iterator_next(&m_iterator);
		return m_datum != NULL;
	}

	long get_index()
	{
		return m_iterator.index;
	}

	t_type *get_datum()
	{
		return m_datum;
	}

private:
	t_type *m_datum;
	s_object_iterator m_iterator;
};

/* ---------- globals */

extern bool debug_objects_ground_plane;
extern bool debug_objects_movement_mode;
extern s_data_array *object_header_data;
extern bool debug_objects_animation_times;
extern bool debug_objects_profile_times;
extern bool debug_objects_disable_node_animation;
extern bool debug_objects_sound_spheres;
extern bool debug_objects_names;
extern bool debug_objects_full_names;
extern bool debug_objects_functions;
extern bool debug_objects_position_velocity;
extern bool debug_objects_origin;
extern bool debug_objects_root_node;
extern bool debug_objects_bounding_spheres;
extern bool debug_objects_dynamic_render_bounding_spheres;
extern bool debug_objects_model_targets;
extern bool debug_objects_collision_models;
extern bool debug_objects_early_movers;
extern bool debug_objects_physics_models;
extern bool debug_objects_contact_points;
extern bool debug_objects_constraints;
extern bool debug_objects_vehicle_physics;
extern bool debug_objects_mass;
extern bool debug_objects_pathfinding;
extern bool debug_objects_node_bounds;
extern bool debug_objects_indices;
extern bool debug_objects_garbage;
extern bool debug_objects_active_nodes;
extern bool debug_object_dump_log;
extern s_damage_owner const *global_damage_owner_unknown;
extern bool allow_all_sounds_on_player;
extern bool debug_object_garbage_collection;
extern bool debug_objects_render_models;
extern bool debug_objects_sentinel_physics_ignore_lag;
extern bool debug_objects_force_awake;
extern bool debug_objects_force_render_time_node_processing;
extern bool debug_objects_ignore_node_masks;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct location;
union real_point3d;

void object_translate(long object_index, real_point3d const *new_position, location const *new_location);
bool object_placement_data_valid(object_placement_data const *);
void object_reconnect_to_map(long object_index, location const *location);
void object_disconnect_from_map(long object_index);
short object_get_markers_by_name(long, char const *, object_marker *, short);
bool object_has_node(long object_index, short node_index);
void object_set_automatic_deactivation(long object_index, bool automatic_deactivation);
void object_inverse_kinematics(long hand_object_index, string_id hand_marker_name, long grip_object_index, string_id grip_marker_name, real_matrix4x3 *node_matrices);
void object_add_scenario_permutation(long object_index, s_scenario_object_permutation *permutation);
void objects_fix_for_deleted_object(long deleted_object_index);
void object_pvs_activate(long object_index);
void object_pvs_set_object(long object_index);
void object_pvs_set_camera_point(short camera_point_index);
void object_pvs_clear(void);
short objects_get_activating_cluster_index(void);
void object_predict(long object_index);
void objects_paparazzi(void);
void object_export_function_values(long object_index);
void object_compute_node_matrices_recursive(long object_index);
real floor(real);
void object_scripting_set_collideable(long object_index, bool collideable);
void object_scripting_set_shield_effect(long object_index, real shield_value, real shield_time);
void objects_scripting_set_scale(long object_index, real scale, short interpolation_frame_count);
void objects_scripting_attach(long parent_object_index, char const *parent_marker_name, long child_object_index, char const *child_marker_name);
void objects_scripting_detach(long parent_object_index, long child_object_index);
void object_scripting_set_velocity(long object_index, real i);
void object_scripting_set_velocity2(long object_index, real i, real j, real k);
bool object_unmarked_function_secondary(long);
bool object_mark_function_secondary(long);
bool object_unmarked_function(long object_index);
bool object_mark_function(long object_index);

/* ---------- inline code */

inline e_object_type object_get_type(long object_index)
{
	return (e_object_type)object_header_get(object_index)->type;
}

inline void object_get_bounding_sphere(long object_index, real_point3d *center, real *radius)
{
	object_datum const *object = object_get(object_index);

	match_assert(OBJECTS_H, 768, center);
	match_assert(OBJECTS_H, 769, radius);

	*center = object->object.bounding_sphere_center;
	*radius = object->object.bounding_sphere_radius;
}

#endif // __OBJECTS_H__
