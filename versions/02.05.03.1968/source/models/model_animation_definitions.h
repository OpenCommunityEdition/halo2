#ifndef __MODEL_ANIMATION_DEFINITIONS_H__
#define __MODEL_ANIMATION_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "animations/animation_constants.h"
#include "cseries/cseries.h"
#include "math/real_math.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	MAXIMUM_FRAMES_PER_ANIMATION = 2048,
	MAXIMUM_NODES_PER_ANIMATION = 64
};

enum
{
	_animation_compressed_bit = 0,
	_animation_world_relative_bit,
	_animation_25Hz_bit,
	NUMBER_OF_ANIMATION_FLAGS
};

/* ---------- forward declarations */

enum string_id;

/* ---------- types */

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
	unsigned long nodes_with_scale_flags[2];
	long unused_scale[1];
	long compressed_data_offset;
	tag_data default_data;
	tag_data data;
};

struct animation_frame_info_xy_translation
{
	real_vector2d offset;
};

struct animation_frame_info_xy_translation_yaw_rotation
{
	real_vector2d offset;
	real yaw;
};

struct animation_frame_info_xyz_translation_yaw_rotation
{
	real_vector3d offset;
	real yaw;
};

/* Starts the compressed data; the offsets count from here. */
struct animation_compressed_data_header
{
	long rotation_keyframe_frame_indices_offset;
	long rotation_default_data_offset;
	long rotation_keyframe_data_offset;
	long translation_keyframe_info_offset;
	long translation_keyframe_frame_indices_offset;
	long translation_default_data_offset;
	long translation_keyframe_data_offset;
	long scale_keyframe_info_offset;
	long scale_keyframe_frame_indices_offset;
	long scale_default_data_offset;
	long scale_keyframe_data_offset;
	unsigned long rotation_keyframe_info[1];
};

struct compressed_quaternion_8byte
{
	short i;
	short j;
	short k;
	short w;
};

/* Has 8 bytes by now, in spite of its name. */
struct compressed_quaternion_6byte
{
	short i;
	short j;
	short k;
	short w;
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

struct animation_graph
{
	tag_block object_overlays;
	tag_block unit_seats;
	tag_block weapon_animations;
	tag_block vehicle_animations;
	tag_block device_animations;
	tag_block unit_damage_animations;
	tag_block first_person_weapon_animations;

	/* animation_graph_sound_reference */
	tag_block sound_references;

	real limp_body_node_collision_radius;
	word flags;
	word pad;

	/* animation_graph_node */
	tag_block nodes;

	/* animation */
	tag_block animations;

	byte unknown_80[28];
	tag_reference animation2_graph;
};

/* ---------- macros */

#define animation_graph_definition_get(index) ((struct animation_graph *)tag_get(MODEL_ANIMATION_GRAPH_TAG, index))
#define animation_graph_get_animation2_graph(graph) ((graph)->animation2_graph.index == NONE ? NULL : animation2_graph_definition_get((graph)->animation2_graph.index))

/* ---------- prototypes/MODEL_ANIMATION_DEFINITIONS.CPP */

void *animation_get_frame_data(animation const *animation, short frame_index);
void *animation_get_frame_info(animation const *animation, short frame_index, short size);
animation *animation_graph_get_animation(animation_graph const *animation_graph, short animation_index);

/* ---------- globals */

extern string_id damage_type_string_id_list[NUMBER_OF_ANIMATION_DAMAGE_TYPES];
extern string_id damage_direction_string_id_list[NUMBER_OF_ANIMATION_DAMAGE_DIRECTIONS];
extern string_id damage_part_string_id_list[];

/* ---------- public code */

inline short animation_loop_frame_index(animation const *animation)
{
	return animation->private_loop_frame_index;
}

inline short animation_key_frame_index(animation const *animation)
{
	return animation->private_key_frame_index;
}

inline short animation_second_key_frame_index(animation const *animation)
{
	return animation->private_second_key_frame_index;
}

inline short animation_sound_frame_index(animation const *animation)
{
	return animation->private_sound_frame_index;
}

/* ---------- public code */

inline byte animation_left_foot_frame_index(animation const *animation)
{
	return animation->private_left_foot_frame_index;
}

inline byte animation_right_foot_frame_index(animation const *animation)
{
	return animation->private_right_foot_frame_index;
}

#endif // __MODEL_ANIMATION_DEFINITIONS_H__
