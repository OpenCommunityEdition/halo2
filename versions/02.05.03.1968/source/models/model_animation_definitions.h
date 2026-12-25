#ifndef __MODEL_ANIMATION_DEFINITIONS_H__
#define __MODEL_ANIMATION_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	ANIMATION_GRAPH_TAG = 'antr',
	ANIMATION_GRAPH_VERSION = 4,
	MAXIMUM_FRAMES_PER_ANIMATION = 2048,
	MAXIMUM_NODES_PER_ANIMATION = 64,
	MAXIMUM_ANIMATIONS_PER_GRAPH = 256,
	MAXIMUM_SOUND_REFERENCES_PER_ANIMATION_GRAPH = 257,
	MINIMUM_COMPRESSED_ANIMATION_FRAME_COUNT = 6
};

enum
{
	_animation_compressed_bit = 0,
	_animation_world_relative_bit,
	_animation_25Hz_bit,
	NUMBER_OF_ANIMATION_FLAGS
};

enum
{
	_joint_type_ball_and_socket = 0,
	_joint_type_hinge,
	_joint_type_no_movement,
	NUMBER_OF_NODE_BLOCK_FLAGS
};

enum
{
	_animation_base = 0,
	_animation_overlay,
	_animation_replacement,
	NUMBER_OF_ANIMATION_TYPES
};

enum
{
	_animation_frame_info_none = 0,
	_animation_frame_info_xy_translation,
	_animation_frame_info_xy_translation_yaw_rotation,
	_animation_frame_info_xyz_translation_yaw_rotation,
	NUMBER_OF_ANIMATION_FRAME_INFO_TYPES
};

enum
{
	_animation_damage_type_soft_ping = 0,
	_animation_damage_type_hard_ping,
	_animation_damage_type_soft_kill,
	_animation_damage_type_hard_kill,
	NUMBER_OF_ANIMATION_DAMAGE_TYPES
};

enum
{
	_animation_damage_direction_front = 0,
	_animation_damage_direction_left,
	_animation_damage_direction_right,
	_animation_damage_direction_back,
	NUMBER_OF_ANIMATION_DAMAGE_DIRECTIONS
};

enum
{
	_object_overlay_mode_frame = 0,
	_object_overlay_mode_scale,
	NUMBER_OF_OBJECT_OVERLAY_MODES
};

/* ---------- types */

struct animation_graph;

struct animation
{
	c_old_string_id name;
	short type;
	short frame_count;
	short frame_size;
	short frame_info_type;
	unsigned long node_list_checksum;
	short node_count;
	short private_loop_frame_index;
	real weight;
	short private_key_frame_index;
	short private_second_key_frame_index;
	short next_animation_index;
	word flags;
	short sound_index;
	short private_sound_frame_index;
	byte private_left_foot_frame_index;
	byte private_right_foot_frame_index;
	short runtime_parent_animation_index;
	real runtime_normalized_weight;
	tag_data frame_info;
	unsigned long nodes_with_translation_flags[2];
	long unused_translation[2];
	unsigned long nodes_with_rotation_flags[2];
	long unused_rotation[2];
	unsigned int nodes_with_scale_flags[2];
	long unused_scale[1];
	long compressed_data_offset;
	tag_data default_data;
	tag_data data;
};

struct animation_graph_node
{
	c_old_string_id name;
	short next_sibling_node_index;
	short first_child_node_index;
	short parent_node_index;
	word pad;
	unsigned long flags;
	real_vector3d base_vector;
	real range;
	long pad1;
};

struct animation_graph_sound_reference
{
	tag_reference sound;
	long crazy_unused;
};

struct animation_aiming_screen_bounds
{
	real negative_yaw_delta;
	real positive_yaw_delta;
	short negative_yaw_frame_count;
	short positive_yaw_frame_count;
	real negative_pitch_delta;
	real positive_pitch_delta;
	short negative_pitch_frame_count;
	short positive_pitch_frame_count;
};

/* ---------- prototypes/MODEL_ANIMATION_DEFINITIONS.CPP */

void *animation_get_frame_data(animation const *animation, short frame_index);
void *animation_get_frame_info(animation const *animation, short frame_index, short size);
animation *animation_graph_get_animation(animation_graph const *, short);

/* ---------- inline code */

inline short animation_loop_frame_index(animation const *animation)
{
	return animation->private_loop_frame_index;
}

inline short animation_key_frame_index(animation const *animation)
{
	return animation->private_key_frame_index;
}

#endif // __MODEL_ANIMATION_DEFINITIONS_H__
