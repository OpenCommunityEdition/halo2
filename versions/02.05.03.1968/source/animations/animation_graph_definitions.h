#ifndef __ANIMATION_GRAPH_DEFINITIONS_H__
#define __ANIMATION_GRAPH_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math_types.h"
#include "models/model_animation_definitions.h"
#include "tag_files/string_ids.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	ANIMATION2_GRAPH_DEFINITION_TAG = 'ant2'
};

/* c_animation2_impulse_definition.m_flags */
enum
{
	_impulse_follows_object_function_bit = 0
};

/* c_animation2_impulse_definition.m_type: what the index of the child depends on */
enum
{
	_impulse_type_blend = NONE,
	_impulse_type_single = 0,
	_impulse_type_weapon_type,
	_impulse_type_weapon_class
};

/* c_animation2_impulse_definition.m_type_child */
enum
{
	_impulse_child_invalid_type = NONE,
	_impulse_child_animation_type = 0,
	_impulse_child_impulse_type,
	_impulse_child_blend_type,
	_impulse_child_suspension_type
};

/* ---------- forward declarations */

class c_animation2_weapon_navigator;
struct animation;
struct animation_aiming_screen_bounds;
struct animation_graph_node;
struct real_matrix4x3;
struct real_orientation;
struct render_model_definition;

/* ---------- classes */

class c_indexing_list_definition
{
public:
	long *get_element(long index) const
	{
		return TAG_BLOCK_GET_ELEMENT(&m_elements, index, long);
	}

	tag_block m_elements;                            /* long */
};

/* Where a name was found in an indexing list. */
class c_indexing_reference
{
public:
	c_indexing_reference();

	void clear();
	void internal_use_the_macros_instead_of_this_function_to_find_name(c_indexing_list_definition const *list, bool sorted, tag_block const *block, long element_size, long name_offset, string_id name, long begin_index);

	long get_offset() const
	{
		return m_offset;
	}

	long get_value() const
	{
		return m_value;
	}

private:
	long m_offset;
	long m_value;
};

class c_animation2_rig_definition
{
public:
	void node_matrices_from_orientations(real_matrix4x3 *node_matrices, real_orientation const *node_orientations, real_point3d const *origin, real_vector3d const *forward, real_vector3d const *up);
	bool build_model_mapping_table(long model_index, long *mapping_table);
	long find_animation(string_id name);
	void animation_get_blend_screen_node_orientations(long animation_index, real yaw, real pitch, animation_aiming_screen_bounds const *blend_screen, real_orientation *node_orientations) const;
	void animation_get_node_orientations(long animation_index, real frame_time, real scale, render_model_definition const *const render_model, real_orientation *node_orientations) const;
	void animation_get_root_matrix(long animation_index, real frame_time, render_model_definition const *render_model, real_matrix4x3 *matrix) const;
	void animation_get_root_velocity(long animation_index, real frame_time, render_model_definition const *render_model, real_vector3d *velocity) const;
	long animation_choose_random_permutation(long animation_index, bool affects_game_state);

	animation_graph_node const *get_node(long node_index) const
	{
		return node_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_nodes, node_index, animation_graph_node);
	}

	animation const *get_animation(long animation_index) const
	{
		return animation_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_animations, animation_index, animation);
	}

	animation_graph_sound_reference const *get_sound_reference(long sound_index) const
	{
		return sound_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_sound_references, sound_index, animation_graph_sound_reference);
	}

	string_id m_name;
	string_id m_default_mode_name;
	real m_default_interpolation_duration;
	tag_block m_sound_references;                    /* animation_graph_sound_reference */
	byte m_unknown_18[4];
	c_indexing_list_definition m_mode_list;
	c_indexing_list_definition m_weapon_type_list;
	c_indexing_list_definition m_weapon_class_list;
	c_indexing_list_definition m_parallel_impulse_list;
	c_indexing_list_definition m_device_impulse_list;  /* overlays that follow the functions of an object, or the position and power of a device */
	byte m_unknown_58[24];
	tag_block m_nodes;                               /* animation_graph_node */
	unsigned long m_node_list_checksum;
	tag_block m_animations;                          /* animation */
	byte m_unknown_8c[12];
};

struct s_animation2_ik_point_definition
{
	string_id marker;
	string_id attach_to_marker;
};

class c_animation2_mode_definition
{
public:
	long acceleration_impulse_index(long index) const;

	long mouth_aperature_impulse_index() const
	{
		return m_mouth_aperature_impulse_index;
	}

	s_animation2_ik_point_definition *get_ik_point(long index) const
	{
		return index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_ik_points, index, s_animation2_ik_point_definition);
	}

	string_id m_name;
	c_indexing_list_definition m_weapon_class_list;
	c_indexing_list_definition m_weapon_type_list;
	c_indexing_list_definition m_state_list;
	c_indexing_list_definition m_parallel_impulse_list;
	c_indexing_list_definition m_device_impulse_list;
	byte m_unknown_40[8];
	string_id m_default_weapon_name;
	real m_interpolation_duration;
	tag_block m_ik_points;                        /* s_animation2_ik_point_definition */
	long m_acceleration_impulse_indices[k_total_acceleration_impulses];
	long m_mouth_aperature_impulse_index;
};

class c_animation2_state_definition
{
public:
	string_id m_name;
	long m_unknown_4;
	long m_default_transition_index;
	long m_transition_list_index;
	long m_default_impulse_index;
	long m_impulse_list_index;
};

class c_animation2_transition_definition
{
public:
	string_id m_state_name;
	string_id m_mode_name;
	real m_interpolation_duration;
	long m_unknown_c;
	long m_default_impulse_index;
	long m_impulse_list_index;
};

class c_animation2_impulse_definition
{
public:
	long get_animation_index(c_animation2_weapon_navigator const *weapon) const;
	long get_animation_index_by_offsets(long weapon_class_offset, long weapon_type_offset) const;

	string_id m_name;
	word m_flags;
	char m_type_child;
	char m_type;
	long m_unknown_8;
	c_indexing_list_definition m_child_list;
	union
	{
		long m_extension_index;                      /* what it is the index of depends on m_type_child */
		long m_blend_screen_index;                   /* a list of them unless the type is _impulse_type_single */
		long m_object_function_index;                /* with _impulse_follows_object_function_bit */
	};

private:
	long *get_pointer_to_child_index(long weapon_class_offset, long weapon_type_offset) const;
};

class c_animation2_weapon_type_definition
{
public:
	string_id m_name;
	string_id m_weapon_class_name;
	string_id m_mode_name;
};

class c_animation2_weapon_class_definition
{
public:
	s_animation2_ik_point_definition *get_ik_point(long index) const
	{
		return TAG_BLOCK_GET_ELEMENT(&m_ik_points, index, s_animation2_ik_point_definition);
	}

	string_id m_name;
	string_id m_grip_marker_name;
	string_id m_hand_marker_name;
	tag_block m_ik_points;                        /* s_animation2_ik_point_definition */
};

/* How far a mass point of a vehicle goes in and out. */
class c_animation2_suspension_definition
{
public:
	short m_mass_point_index;
	short m_animation_index;
	real m_full_extension_ground_depth;
	real m_full_compression_ground_depth;
};

class c_animation2_graph_definition
{
public:
	c_indexing_reference mode_find_weapon_type(long mode_index, string_id name) const;
	c_indexing_reference mode_find_weapon_class(long mode_index, string_id name) const;
	long rig_find_weapon_class(long rig_index, string_id name) const;
	long rig_find_weapon_type(long rig_index, string_id name) const;
	long rig_find_mode(long rig_index, string_id name) const;
	long state_find_impulse(long state_index, string_id impulse_name) const;
	long state_find_transition(long state_index, string_id mode_name, string_id state_name) const;
	long mode_find_state(long mode_index, string_id name) const;
	long rig_find_parallel_impulse(long rig_index, string_id impulse_name) const;
	long mode_find_parallel_impulse(long mode_index, string_id impulse_name) const;
	long transition_find_impulse(long transition_index, string_id name) const;
	long impulse_find_impulse(long impulse_index, string_id blend_name) const;
	long impulse_get_blend_screen(long impulse_index, c_animation2_weapon_navigator const *const weapon) const;
	long impulse_get_animation(long impulse_index, c_animation2_weapon_navigator const *weapon) const;

	c_animation2_suspension_definition *get_suspension_data(long suspension_index) const
	{
		return suspension_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_suspensions, suspension_index, c_animation2_suspension_definition);
	}

	c_indexing_list_definition *get_indexing_list(long list_index) const
	{
		return list_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_indexing_lists, list_index, c_indexing_list_definition);
	}

	c_animation2_rig_definition *get_rig(long rig_index) const
	{
		return rig_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_rigs, rig_index, c_animation2_rig_definition);
	}

	c_animation2_mode_definition *get_mode(long mode_index) const
	{
		return mode_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_modes, mode_index, c_animation2_mode_definition);
	}

	c_animation2_state_definition *get_state(long state_index) const
	{
		return state_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_states, state_index, c_animation2_state_definition);
	}

	c_animation2_transition_definition *get_transition(long transition_index) const
	{
		return transition_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_transitions, transition_index, c_animation2_transition_definition);
	}

	c_animation2_impulse_definition *get_impulse(long impulse_index) const
	{
		return impulse_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_impulses, impulse_index, c_animation2_impulse_definition);
	}

	animation_aiming_screen_bounds *get_blend_screen(long blend_screen_index) const
	{
		return blend_screen_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_blend_screens, blend_screen_index, animation_aiming_screen_bounds);
	}

	c_animation2_weapon_type_definition *get_weapon_type(long weapon_type_index) const
	{
		return weapon_type_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_weapon_types, weapon_type_index, c_animation2_weapon_type_definition);
	}

	c_animation2_weapon_class_definition *get_weapon_class(long weapon_class_index) const
	{
		return weapon_class_index == NONE ? NULL : TAG_BLOCK_GET_ELEMENT(&m_weapon_classes, weapon_class_index, c_animation2_weapon_class_definition);
	}

	byte m_unknown_0[20];
	tag_reference m_default_graph;
	long m_default_rig_index;
	string_id m_default_state_name;
	tag_block m_indexing_lists;                      /* c_indexing_list_definition */
	tag_block m_rigs;                                /* c_animation2_rig_definition */
	tag_block m_modes;                               /* c_animation2_mode_definition */
	tag_block m_states;                              /* c_animation2_state_definition */
	tag_block m_transitions;                         /* c_animation2_transition_definition */
	tag_block m_impulses;                            /* c_animation2_impulse_definition */
	tag_block m_blend_screens;                       /* animation_aiming_screen_bounds */
	byte m_unknown_80[12];
	tag_block m_weapon_types;                        /* c_animation2_weapon_type_definition */
	tag_block m_weapon_classes;                      /* c_animation2_weapon_class_definition */
	byte m_unknown_a4[12];
	tag_block m_suspensions;                         /* c_animation2_suspension_definition */
};

/* ---------- macros */

#define animation2_graph_definition_get(index) ((c_animation2_graph_definition *)tag_get(ANIMATION2_GRAPH_DEFINITION_TAG, index))

#endif // __ANIMATION_GRAPH_DEFINITIONS_H__
