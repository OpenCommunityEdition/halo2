/* ---------- headers */

#include <ctype.h>
#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/debug_memory.h"
#include "math/real_math.h"
#include "tag_files/files.h"
#include "tool/animations/intermediate_animation.h"
#include "tool/skeletons/intermediate_skeleton.h"
#include "animations/animation_compute_orientations.h"
#include "animations/animation_constants.h"
#include "animations/animation_data.h"
#include "tag_files/string_ids.h"
#include "tag_files/tag_groups.h"
#include <stdio.h>

/* ---------- constants */

#define THIS_FILE ".\\animations\\intermediate_animation.cpp"

#define EXPORTED_UNITS_TO_WORLD_UNITS 0.01f

enum
{
	MAXIMUM_PARSED_STRING_LENGTH = 2048
};

/* ---------- structures */

/* The uncompressed data of an animation: rotations, translations and scales of the animated nodes, all frames of a node together. */
struct s_uncompressed_animation_header
{
	s_animation_codec_header header;
	unsigned long rotation_stride;
	unsigned long translation_stride;
	unsigned long scale_stride;
};

/* ---------- prototypes */

static void intermediate_animation_actor_delete(intermediate_animation const *animation, intermediate_animation_actor *actor);
static void intermediate_animation_frame_delete(intermediate_animation_actor const *actor, intermediate_animation_frame *frame);
static void parse_animation(char const *data, intermediate_animation *animation);
static void parse_actor(char const *data, intermediate_animation *animation, intermediate_animation_actor *actor);
static void parse_frame(char const *data, intermediate_animation_actor const *actor, intermediate_animation_frame *frame);
static void parse_actor_node(char const *data, intermediate_animation_actor_node *node);
static void parse_frame_node(char const *data, intermediate_animation_frame_node *node);
static void parse_orientation(char const *data, real_orientation *orientation);
static void parse_string(char *string, unsigned long string_size);
static void fix__actor_nodes(intermediate_animation_actor *actor);
static bool fix__actor_orientations(intermediate_animation_actor *actor);

/* ---------- globals */

long global_version_number;
static bool global_parse_error;

/* ---------- code */

static __forceinline long parse_integer()
{
	char string[MAXIMUM_PARSED_STRING_LENGTH];

	parse_string(string, sizeof(string));

	return atoi(string);
}

static __forceinline real parse_real()
{
	char string[MAXIMUM_PARSED_STRING_LENGTH];

	parse_string(string, sizeof(string));

	return atof(string);
}

intermediate_animation::intermediate_animation()
{
	parent_directory_name[0] = '\0';
	name[0] = '\0';
	export_time = NONE;
	frame_rate = -1.0f;
	frame_count = NONE;
}

intermediate_animation_actor::intermediate_animation_actor()
{
	name[0] = '\0';
	node_count = NONE;
	node_list_checksum = 0;
}

intermediate_animation_actor_node::intermediate_animation_actor_node()
{
	name[0] = '\0';
	parent_node_index = NONE;
	first_child_node_index = NONE;
	next_sibling_node_index = NONE;
	touches_world = false;
	child_touches_world = false;
	descendant_touches_world = false;
}

intermediate_animation_frame_node::intermediate_animation_frame_node()
{
	orientation = *global_identity_orientation;
	compressed_orientation = *global_identity_orientation;
	local_matrix = *global_identity4x3;
	world_matrix = *global_identity4x3;
	compressed_local_matrix = *global_identity4x3;
	compressed_world_matrix = *global_identity4x3;
	default_translation = *global_origin3d;
	unknown_11C = *global_origin3d;
	unknown_128 = *global_origin3d;
}

intermediate_animation *intermediate_animation_new_from_jma(s_file_reference *file)
{
	intermediate_animation *animation = new intermediate_animation;
	bool success = false;

	if (animation)
	{
		unsigned long size;
		char *data = static_cast<char *>(file_read_into_memory(file, &size));

		if (data)
		{
			unsigned long i;

			animation->file_checksum = 0;
			for (i = 0; i<size; i++)
			{
				animation->file_checksum += (byte)data[i];
			}
			data[size-1] = '\0';

			file_reference_get_name(file, FLAG(_name_parent_directory_bit), animation->parent_directory_name);
			file_reference_get_name(file, FLAG(_name_filename_bit), animation->name);

			parse_animation(data, animation);

			if (!global_parse_error)
			{
				success = true;
			}

			match_free(THIS_FILE, 165, data);
		}

		if (!success)
		{
			intermediate_animation_delete(animation);
			animation = NULL;
		}
	}

	return animation;
}

void intermediate_animation_delete(intermediate_animation *animation)
{
	match_assert(THIS_FILE, 214, animation);

	if (animation->actors.count)
	{
		short actor_index;

		for (actor_index = 0; actor_index<animation->actors.count; actor_index++)
		{
			intermediate_animation_actor_delete(animation, &animation->actors[actor_index]);
		}

		animation->actors.resize_fill(0, 0);
	}

	delete animation;
}

static void intermediate_animation_actor_delete(intermediate_animation const *animation, intermediate_animation_actor *actor)
{
	match_assert(THIS_FILE, 237, animation);
	match_assert(THIS_FILE, 238, actor);

	if (animation->frame_count)
	{
		short frame_index;

		for (frame_index = 0; frame_index<actor->frames.count; frame_index++)
		{
			intermediate_animation_frame_delete(actor, &actor->frames[frame_index]);
		}

		actor->frames.resize_fill(0, 0);
	}
}

static void intermediate_animation_frame_delete(intermediate_animation_actor const *actor, intermediate_animation_frame *frame)
{
	match_assert(THIS_FILE, 259, actor);
	match_assert(THIS_FILE, 260, frame);

	if (actor->node_count)
	{
		frame->nodes.resize_fill(0, 0);
	}
}

static void parse_animation(char const *data, intermediate_animation *animation)
{
	char *token;
	long version_number;

	match_assert(THIS_FILE, 276, data);
	match_assert(THIS_FILE, 277, animation);

	token = strtok_debug(const_cast<char *>(data), "\n\r\t");

	if (token && (version_number = atoi(token))>=FIRST_INTERMEDIATE_ANIMATION_VERSION && version_number<=INTERMEDIATE_ANIMATION_BIPED_CONTROL_VERSION)
	{
		short actor_count;

		global_version_number = version_number;
		global_parse_error = false;

		if (version_number>=INTERMEDIATE_ANIMATION_VERSION)
		{
			animation->export_time = parse_integer();
		}

		animation->frame_count = parse_integer();
		animation->frame_rate = parse_real();
		actor_count = parse_integer();

		if (animation->frame_count>0 && animation->frame_count<MAXIMUM_FRAMES_PER_INTERMEDIATE_ANIMATION)
		{
			if (actor_count>0 && actor_count<MAXIMUM_ACTORS_PER_INTERMEDIATE_ANIMATION)
			{
				short actor_index;

				animation->actors.resize_fill(actor_count, 0);

				for (actor_index = 0; !global_parse_error && actor_index<actor_count; actor_index++)
				{
					parse_actor(data, animation, &animation->actors[actor_index]);
				}
			}
			else
			{
				error(_error_category_animation, _error_silent, "### ERROR too many actors in animation.\n");
				animation->actors.count = 0;
				global_parse_error = true;
			}
		}
		else
		{
			error(_error_category_animation, _error_silent, "### ERROR too many frames in animation.\n");
			animation->actors.count = 0;
			global_parse_error = true;
		}
	}
	else
	{
		error(_error_category_animation, _error_silent, "### ERROR wrong version number.\n");
		global_parse_error = true;
	}
}

static void parse_actor(char const *data, intermediate_animation *animation, intermediate_animation_actor *actor)
{
	match_assert(THIS_FILE, 333, data);
	match_assert(THIS_FILE, 334, animation);
	match_assert(THIS_FILE, 335, actor);

	parse_string(actor->name, sizeof(actor->name));
	actor->node_count = parse_integer();

	if (global_version_number<INTERMEDIATE_ANIMATION_VERSION)
	{
		actor->node_list_checksum = parse_integer();
	}
	else
	{
		actor->node_list_checksum = 0;
	}

	if (actor->node_count>0 && actor->node_count<MAXIMUM_NODES_PER_INTERMEDIATE_ANIMATION)
	{
		short node_index;
		short frame_index;

		if (global_version_number>INTERMEDIATE_ANIMATION_NODE_NAMES_VERSION)
		{
			actor->nodes.resize_fill(actor->node_count, 0);

			for (node_index = 0; !global_parse_error && node_index<actor->node_count; node_index++)
			{
				parse_actor_node(data, &actor->nodes[node_index]);
			}
		}
		else if (global_version_number>FIRST_INTERMEDIATE_ANIMATION_VERSION)
		{
			for (node_index = 0; node_index<actor->node_count; node_index++)
			{
				char string[MAXIMUM_PARSED_STRING_LENGTH];

				parse_string(string, sizeof(string));
			}
		}

		actor->frames.resize_fill(animation->frame_count, 0);

		for (frame_index = 0; !global_parse_error && frame_index<animation->frame_count; frame_index++)
		{
			parse_frame(data, actor, &actor->frames[frame_index]);
		}

		actor->biped_control_orientations.clear();
		if (!global_parse_error)
		{
			if (global_version_number>=INTERMEDIATE_ANIMATION_BIPED_CONTROL_VERSION && parse_integer())
			{
				actor->biped_control_orientations.resize_fill(animation->frame_count, 0);
				for (frame_index = 0; !global_parse_error && frame_index<animation->frame_count; frame_index++)
				{
					parse_orientation(data, &actor->biped_control_orientations[frame_index]);
				}
			}

			if (!global_parse_error)
			{
				fix__actor_nodes(actor);
			}
		}
	}
	else
	{
		error(_error_category_animation, _error_silent, "### ERROR too many nodes in actor.\n");
		actor->node_count = 0;
		global_parse_error = true;
		animation->frame_count = 0;
	}
}

static void parse_frame(char const *data, intermediate_animation_actor const *actor, intermediate_animation_frame *frame)
{
	short node_index;

	match_assert(THIS_FILE, 400, data);
	match_assert(THIS_FILE, 401, actor);
	match_assert(THIS_FILE, 402, frame);

	frame->nodes.resize_fill(actor->node_count, 0);

	for (node_index = 0; !global_parse_error && node_index<actor->node_count; node_index++)
	{
		parse_frame_node(data, &frame->nodes[node_index]);
	}
}

static void parse_actor_node(char const *data, intermediate_animation_actor_node *node)
{
	match_assert(THIS_FILE, 451, data);
	match_assert(THIS_FILE, 452, node);

	parse_string(node->name, sizeof(node->name));

	if (global_version_number<INTERMEDIATE_ANIMATION_VERSION)
	{
		node->first_child_node_index = parse_integer();
		node->next_sibling_node_index = parse_integer();
		node->parent_node_index = NONE;
	}
	else
	{
		node->parent_node_index = parse_integer();
		node->first_child_node_index = NONE;
		node->next_sibling_node_index = NONE;
	}
}

static void parse_orientation(char const *data, real_orientation *orientation)
{
	bool new_version = global_version_number>=INTERMEDIATE_ANIMATION_VERSION;

	match_assert(THIS_FILE, 478, data);
	match_assert(THIS_FILE, 479, orientation);

	orientation->translation.x = parse_real();
	orientation->translation.y = parse_real();
	orientation->translation.z = parse_real();

	orientation->translation.x *= EXPORTED_UNITS_TO_WORLD_UNITS;
	orientation->translation.y *= EXPORTED_UNITS_TO_WORLD_UNITS;
	orientation->translation.z *= EXPORTED_UNITS_TO_WORLD_UNITS;

	orientation->rotation.v.i = parse_real();
	orientation->rotation.v.j = parse_real();
	orientation->rotation.v.k = parse_real();
	orientation->rotation.w = parse_real();

	if (new_version!=true)
	{
		orientation->rotation.w *= -1.0f;
	}

	quaternion_normalize(&orientation->rotation);

	orientation->scale = parse_real();
}

static void parse_frame_node(char const *data, intermediate_animation_frame_node *node)
{
	match_assert(THIS_FILE, 514, data);
	match_assert(THIS_FILE, 515, node);

	parse_orientation(data, &node->orientation);
}

static void parse_string(char *string, unsigned long string_size)
{
	char *token = strtok_debug(NULL, "\n\r\t");

	if (token)
	{
		bool found_character;
		short index;

		csstrnzcpy(string, token, string_size);
		csstrnlwr(string, string_size);
		found_character = false;

		for (index = strlen(string)-1; index>=0; index--)
		{
			if (!isprint(string[index]))
			{
				string[index] = '_';
			}

			if (isspace(string[index]))
			{
				if (!found_character)
				{
					string[index] = '\0';
				}
			}
			else
			{
				found_character = true;
			}
		}

		if (string[0]=='\0')
		{
			csstrnzcpy(string, "<empty string>", string_size);
		}
	}
	else
	{
		if (!global_parse_error)
		{
			error(_error_category_animation, _error_silent, "### ERROR reached end of file during parse.\n");
		}

		global_parse_error = true;
		csstrnzcpy(string, "<eof>", string_size);
	}
}

static void fix__actor_nodes(intermediate_animation_actor *actor)
{
	{
		intermediate_skeleton skeleton;
		long frame_index;

		skeleton.create(&actor->nodes[0], actor->nodes.count);
		skeleton.process_sorted_order();
		skeleton.apply_node_remap(&actor->nodes[0], actor->nodes.count);
		actor->node_list_checksum = skeleton.get_checksum();

		for (frame_index = 0; frame_index<actor->frames.count; frame_index++)
		{
			intermediate_animation_frame *frame = &actor->frames[frame_index];

			skeleton.apply_array_reorder(&frame->nodes[0], frame->nodes.count);
		}
	}

	if (global_version_number>=INTERMEDIATE_ANIMATION_VERSION)
	{
		fix__actor_orientations(actor);
	}
}

/* the exported orientations are relative to the root of the actor, those of the animation relative to the parent */
static bool fix__actor_orientations(intermediate_animation_actor *actor)
{
	for (short exported_frame_index = 0; exported_frame_index<actor->frames.count; exported_frame_index++)
	{
		intermediate_animation_frame *frame = &actor->frames[exported_frame_index];

		for (short exported_node_index = 0; exported_node_index<actor->node_count; exported_node_index++)
		{
			frame->nodes[exported_node_index].exported_orientation = frame->nodes[exported_node_index].orientation;
		}
	}

	if (global_version_number>=INTERMEDIATE_ANIMATION_VERSION)
	{
		short frame_index;

		for (frame_index = 0; frame_index<actor->frames.count; frame_index++)
		{
			intermediate_animation_frame *frame = &actor->frames[frame_index];
			short node_index;

			for (node_index = actor->node_count-1; node_index>=0; node_index--)
			{
				intermediate_animation_frame_node *child_frame_node = &frame->nodes[node_index];
				intermediate_animation_actor_node *child_actor_node = &actor->nodes[node_index];

				if (node_index!=child_actor_node->parent_node_index && child_actor_node->parent_node_index!=NONE)
				{
					intermediate_animation_frame_node *parent_frame_node;
					real_orientation inverse_parent_orientation;

					match_assert(THIS_FILE, 681, node_index > child_actor_node->parent_node_index);

					parent_frame_node = &frame->nodes[child_actor_node->parent_node_index];
					orientation_inverse(&parent_frame_node->orientation, &inverse_parent_orientation);
					orientations_multiply(&inverse_parent_orientation, &child_frame_node->orientation, &child_frame_node->orientation);
				}
			}
		}

		return true;
	}

	return false;
}

intermediate_animation_actor_node &intermediate_animation_actor_node::operator=(intermediate_animation_actor_node const &node)
{
	long index;

	csmemcpy(name, node.name, sizeof(name));
	parent_node_index = node.parent_node_index;
	first_child_node_index = node.first_child_node_index;
	next_sibling_node_index = node.next_sibling_node_index;
	touches_world = node.touches_world;
	child_touches_world = node.child_touches_world;
	descendant_touches_world = node.descendant_touches_world;

	unknown_50.resize_fill(node.unknown_50.count, 0);
	for (index = 0; index<unknown_50.count; index++)
	{
		*unknown_50.get_element(index) = *node.unknown_50.get_element(index);
	}

	for (long stream_index = 0; stream_index<NUMBER_OF_INTERMEDIATE_ANIMATION_STREAMS; stream_index++)
	{
		keyframe_frame_indices[stream_index].resize_fill(node.keyframe_frame_indices[stream_index].count, 0);

		/* an original bug: the count of the other array */
		for (index = 0; index<unknown_50.count; index++)
		{
			*keyframe_frame_indices[stream_index].get_element(index) = *node.keyframe_frame_indices[stream_index].get_element(index);
		}
	}

	return *this;
}

void intermediate_actor_get_animated_node_flags(long animation_type, unsigned long *translation_flags, unsigned long *rotation_flags, unsigned long *scale_flags, long bit_count, intermediate_animation_actor const *actor)
{
	long frame_count;
	long flags_size;
	long node_count;
	intermediate_animation_frame const *first_frame;

	match_assert(THIS_FILE, 1461, actor);

	frame_count = actor->frames.count - 1;
	flags_size = BIT_VECTOR_SIZE_IN_LONGS(bit_count) * sizeof(unsigned long);
	node_count = actor->node_count;
	first_frame = actor->frames.elements;

	csmemset(translation_flags, 0, flags_size);
	csmemset(rotation_flags, 0, flags_size);
	csmemset(scale_flags, 0, flags_size);

	for (short node_index = 0; node_index<node_count; node_index++)
	{
		real_orientation const *first_orientation = &first_frame->nodes.elements[node_index].orientation;
		bool rotation_constant = true;
		bool translation_constant = true;
		bool scale_constant = true;

		for (short frame_index = 0; frame_index<frame_count; frame_index++)
		{
			/* the first frame of an overlay or replacement is its base */
			long actor_frame_index = animation_type==_animation_base ? frame_index : frame_index + 1;
			real_orientation const *orientation = &actor->frames.elements[actor_frame_index].nodes.elements[node_index].orientation;

			rotation_constant &= realcmp(first_orientation->rotation.w, orientation->rotation.w)
				&& realcmp(first_orientation->rotation.v.i, orientation->rotation.v.i)
				&& realcmp(first_orientation->rotation.v.j, orientation->rotation.v.j)
				&& realcmp(first_orientation->rotation.v.k, orientation->rotation.v.k);
			translation_constant &= realcmp(first_orientation->translation.x, orientation->translation.x)
				&& realcmp(first_orientation->translation.y, orientation->translation.y)
				&& realcmp(first_orientation->translation.z, orientation->translation.z);
			scale_constant &= realcmp(first_orientation->scale, orientation->scale);
		}

		BIT_VECTOR_SET_FLAG(rotation_flags, node_index, !rotation_constant);
		BIT_VECTOR_SET_FLAG(translation_flags, node_index, !translation_constant);
		BIT_VECTOR_SET_FLAG(scale_flags, node_index, !scale_constant);
	}
}

static bool rotation_is_valid(real_quaternion const *q)
{
	real length_error = q->v.i * q->v.i + q->v.j * q->v.j + q->v.k * q->v.k + q->w * q->w - 1.0f;

	return valid_real(length_error) && fabs(length_error) < k_valid_real_epsilon;
}

/* the rotation of an overlay is relative to its first frame */
static void copy_rotation(real_quaternion const *rotation, real_quaternion *destination, real_quaternion const *base_rotation, long animation_type)
{
	match_assert(THIS_FILE, 1540, destination);

	if (animation_type==_animation_overlay)
	{
		real_quaternion inverse_base_rotation = *base_rotation;
		real_quaternion result;

		quaternion_inverse(&inverse_base_rotation);
		quaternions_multiply(&inverse_base_rotation, rotation, &result);
		*destination = result;
	}
	else
	{
		*destination = *rotation;
	}
}

real_orientation *intermediate_animation_actor::get_biped_control_orientation(long frame_index)
{
	match_assert(THIS_FILE, 936, frame_index>=0 && frame_index<biped_control_orientations.count);

	return biped_control_orientations.get_element(frame_index);
}

static void intermediate_actor_get_movement_orientations(intermediate_animation_actor *intermediate_actor, short frame_index, real_orientation **frame_orientation, real_orientation **next_orientation, real_orientation **first_orientation, real_orientation **orientation_to_adjust)
{
	match_assert(THIS_FILE, 948, next_orientation);
	match_assert(THIS_FILE, 949, frame_orientation);
	match_assert(THIS_FILE, 950, first_orientation);
	match_assert(THIS_FILE, 951, orientation_to_adjust);

	*next_orientation = NULL;
	*frame_orientation = NULL;
	*first_orientation = NULL;
	*orientation_to_adjust = NULL;

	if (intermediate_actor->biped_control_orientations.count)
	{
		*frame_orientation = intermediate_actor->get_biped_control_orientation(frame_index);
		*next_orientation = intermediate_actor->get_biped_control_orientation(frame_index + 1);
		*first_orientation = intermediate_actor->get_biped_control_orientation(0);
		*orientation_to_adjust = &intermediate_actor->frames.elements[frame_index + 1].nodes.elements->orientation;
	}
	else
	{
		*frame_orientation = &intermediate_actor->frames.elements[frame_index].nodes.elements->orientation;
		*next_orientation = &intermediate_actor->frames.elements[frame_index + 1].nodes.elements->orientation;
		*first_orientation = &intermediate_actor->frames.elements[0].nodes.elements->orientation;
		*orientation_to_adjust = NULL;
	}

	match_assert(THIS_FILE, 988, *next_orientation);
	match_assert(THIS_FILE, 989, *frame_orientation);
	match_assert(THIS_FILE, 990, *first_orientation);
}

/* the movement from a frame to the next one, which is taken out of the orientation of the root */
static void intermediate_actor_extract_frame_movement(intermediate_animation_actor *intermediate_actor, short frame_index, bool use_z, bool use_yaw, real_vector3d const *movement_vector, real_vector3d *translation_result, real *yaw_result)
{
	real_orientation *frame_orientation = NULL;
	real_orientation *next_orientation = NULL;
	real_orientation *first_orientation = NULL;
	real_orientation *orientation_to_adjust = NULL;
	real_vector3d frame_offset;
	real_vector3d total_offset;
	real frame_yaw = 0.0f;
	real total_yaw = 0.0f;

	match_assert(THIS_FILE, 1003, intermediate_actor);
	match_assert(THIS_FILE, 1004, translation_result);
	match_assert(THIS_FILE, 1005, yaw_result);

	intermediate_actor_get_movement_orientations(intermediate_actor, frame_index, &frame_orientation, &next_orientation, &first_orientation, &orientation_to_adjust);

	vector_from_points3d(&frame_orientation->translation, &next_orientation->translation, &frame_offset);
	if (!use_z)
	{
		frame_offset.k = 0.0f;
	}
	vector_from_points3d(&first_orientation->translation, &next_orientation->translation, &total_offset);
	if (!use_z)
	{
		total_offset.k = 0.0f;
	}

	if (use_yaw)
	{
		real_point3d first_angles;
		real_point3d frame_angles;
		real_point3d next_angles;
		real_matrix4x3 rotation;

		quaternion_to_euler_angles(&first_orientation->rotation, &first_angles);
		quaternion_to_euler_angles(&frame_orientation->rotation, &frame_angles);
		quaternion_to_euler_angles(&next_orientation->rotation, &next_angles);
		frame_yaw = next_angles.y - frame_angles.y;
		total_yaw = next_angles.y - first_angles.y;
		matrix4x3_rotation_from_angles(&rotation, -total_yaw, 0.0f, 0.0f);
		matrix4x3_transform_vector(&rotation, &frame_offset, &frame_offset);
	}
	else if (movement_vector)
	{
		scale_vector3d(movement_vector, dot_product3d(&frame_offset, movement_vector), &frame_offset);
		scale_vector3d(movement_vector, dot_product3d(&total_offset, movement_vector), &total_offset);
	}

	*translation_result = frame_offset;
	*yaw_result = frame_yaw;

	next_orientation->translation.x -= total_offset.i;
	next_orientation->translation.y -= total_offset.j;
	next_orientation->translation.z -= total_offset.k;
	if (orientation_to_adjust)
	{
		orientation_to_adjust->translation.x -= total_offset.i;
		orientation_to_adjust->translation.y -= total_offset.j;
		orientation_to_adjust->translation.z -= total_offset.k;
	}

	if (use_yaw)
	{
		real_point3d angles;
		real_quaternion inverse_yaw_rotation;

		set_real_point3d(&angles, 0.0f, -total_yaw, 0.0f);
		quaternion_from_euler_angles(&inverse_yaw_rotation, &angles);
		quaternions_multiply(&inverse_yaw_rotation, &next_orientation->rotation, &next_orientation->rotation);
		if (orientation_to_adjust)
		{
			quaternions_multiply(&inverse_yaw_rotation, &orientation_to_adjust->rotation, &orientation_to_adjust->rotation);
		}
	}
}

/* true if the actor moves along a straight line */
static bool intermediate_actor_get_movement_vector(intermediate_animation_actor *intermediate_actor, real_vector3d *movement_vector, long frame_count)
{
	real_orientation *frame_orientation = NULL;
	real_orientation *next_orientation = NULL;
	real_orientation *first_orientation = NULL;
	real_orientation *orientation_to_adjust;
	bool straight = true;

	match_assert(THIS_FILE, 1259, intermediate_actor);
	match_assert(THIS_FILE, 1260, movement_vector);

	set_real_vector3d(movement_vector, 0.0f, 0.0f, 0.0f);
	intermediate_actor_get_movement_orientations(intermediate_actor, (short)(frame_count - 1), &frame_orientation, &next_orientation, &first_orientation, &orientation_to_adjust);
	vector_from_points3d(&first_orientation->translation, &next_orientation->translation, movement_vector);

	for (long frame_index = 0; frame_index<frame_count - 1 && straight; frame_index++)
	{
		intermediate_actor_get_movement_orientations(intermediate_actor, (short)frame_index, &frame_orientation, &next_orientation, &first_orientation, &orientation_to_adjust);
		if (square_root(point_to_line_distance_squared3d(&next_orientation->translation, &first_orientation->translation, movement_vector)) > 0.1f)
		{
			straight = false;
		}
	}

	normalize3d(movement_vector);

	return straight;
}

bool intermediate_actor_build_frame_info(long frame_info_type, long animation_type, long frame_count, dynamic_array *frame_info_data, intermediate_animation_actor *intermediate_actor, string_id root_node_name)
{
	bool result = true;
	real_vector3d movement;
	real_vector3d *movement_vector;
	string_id actor_root_node_name;

	dynamic_array_resize(frame_info_data, 0);
	actor_root_node_name = string_id_new(intermediate_actor->nodes.get_element(0)->name);
	movement_vector = intermediate_actor_get_movement_vector(intermediate_actor, &movement, frame_count) ? &movement : NULL;

	if (root_node_name==_string_id_invalid || actor_root_node_name==root_node_name)
	{
		short frame_index;

		switch (frame_info_type)
		{
			case _animation_frame_info_none:
				dynamic_array_resize(frame_info_data, 0);
				break;

			case _animation_frame_info_xy_translation:
				match_assert(THIS_FILE, 1340, animation_type==_animation_base);

				if (dynamic_array_resize(frame_info_data, frame_count * sizeof(animation_frame_info_xy_translation)))
				{
					animation_frame_info_xy_translation *frame_info = (animation_frame_info_xy_translation *)dynamic_array_get_element(frame_info_data, 0, sizeof(byte));

					for (frame_index = (short)(frame_count - 1); frame_index>=0; frame_index--)
					{
						real_vector3d translation;
						real yaw;

						intermediate_actor_extract_frame_movement(intermediate_actor, frame_index, false, false, movement_vector, &translation, &yaw);
						frame_info[frame_index].offset.i = translation.i;
						frame_info[frame_index].offset.j = translation.j;
					}
				}
				else
				{
					printf("failed to allocate xy-translation frame data");
					result = false;
				}
				break;

			case _animation_frame_info_xy_translation_yaw_rotation:
				match_assert(THIS_FILE, 1379, animation_type==_animation_base);

				if (dynamic_array_resize(frame_info_data, frame_count * sizeof(animation_frame_info_xy_translation_yaw_rotation)))
				{
					animation_frame_info_xy_translation_yaw_rotation *frame_info = (animation_frame_info_xy_translation_yaw_rotation *)dynamic_array_get_element(frame_info_data, 0, sizeof(byte));

					for (frame_index = (short)(frame_count - 1); frame_index>=0; frame_index--)
					{
						real_vector3d translation;

						intermediate_actor_extract_frame_movement(intermediate_actor, frame_index, false, true, movement_vector, &translation, &frame_info[frame_index].yaw);
						frame_info[frame_index].offset.i = translation.i;
						frame_info[frame_index].offset.j = translation.j;
					}
				}
				else
				{
					printf("failed to allocate xy-translation yaw-rotation frame data");
					result = false;
				}
				break;

			case _animation_frame_info_xyz_translation_yaw_rotation:
				match_assert(THIS_FILE, 1418, animation_type==_animation_base);

				if (dynamic_array_resize(frame_info_data, frame_count * sizeof(animation_frame_info_xyz_translation_yaw_rotation)))
				{
					animation_frame_info_xyz_translation_yaw_rotation *frame_info = (animation_frame_info_xyz_translation_yaw_rotation *)dynamic_array_get_element(frame_info_data, 0, sizeof(byte));

					for (frame_index = (short)(frame_count - 1); frame_index>=0; frame_index--)
					{
						intermediate_actor_extract_frame_movement(intermediate_actor, frame_index, true, true, movement_vector, &frame_info[frame_index].offset, &frame_info[frame_index].yaw);
					}
				}
				else
				{
					printf("failed to allocate xyz-translation yaw-rotation frame data");
					result = false;
				}
				break;
		}
	}

	return result;
}

bool intermediate_actor_build_uncompressed_data(unsigned long const *translation_flags, unsigned long const *rotation_flags, unsigned long const *scale_flags, array_template<byte> *uncompressed_data, long node_count, long frame_count, long animation_type, intermediate_animation_actor const *intermediate_actor)
{
	intermediate_animation_frame const *first_frame = intermediate_actor->frames.elements;
	long total_rotated_nodes = bit_vector_count_bits(rotation_flags, node_count);
	long total_translated_nodes = bit_vector_count_bits(translation_flags, node_count);
	long total_scaled_nodes = bit_vector_count_bits(scale_flags, node_count);
	long animated_rotation_size = frame_count * total_rotated_nodes * sizeof(real_quaternion);
	long animated_translation_size = frame_count * total_translated_nodes * sizeof(real_point3d);
	long total_animated_data_size = sizeof(s_uncompressed_animation_header) + animated_rotation_size + animated_translation_size + frame_count * total_scaled_nodes * sizeof(real);
	s_uncompressed_animation_header *animation_header;
	real_quaternion *animated_rotation_data;
	real_quaternion *animated_rotation_data_start;
	real_point3d *animated_translation_data;
	real *animated_scale_data;
	long node_index;
	long frame_index;

	uncompressed_data->resize_fill(total_animated_data_size, 0);
	animation_header = (s_uncompressed_animation_header *)uncompressed_data->elements;
	csmemset(animation_header, 0, sizeof(*animation_header));
	animation_header->header.compression_type = 2;
	animation_header->header.total_rotated_nodes = (byte)total_rotated_nodes;
	animation_header->header.total_translated_nodes = (byte)total_translated_nodes;
	animation_header->header.total_scaled_nodes = (byte)total_scaled_nodes;
	animation_header->header.translation_offset = sizeof(*animation_header) + animated_rotation_size;
	animation_header->header.scale_offset = sizeof(*animation_header) + animated_rotation_size + animated_translation_size;
	animation_header->rotation_stride = frame_count * sizeof(real_quaternion);
	animation_header->translation_stride = frame_count * sizeof(real_point3d);
	animation_header->scale_stride = frame_count * sizeof(real);

	animated_rotation_data_start = (real_quaternion *)(uncompressed_data->elements + sizeof(*animation_header));
	animated_rotation_data = animated_rotation_data_start;
	animated_translation_data = (real_point3d *)(uncompressed_data->elements + animation_header->header.translation_offset);
	animated_scale_data = (real *)(uncompressed_data->elements + animation_header->header.scale_offset);

	for (node_index = 0; node_index<node_count; node_index++)
	{
		if (BIT_VECTOR_TEST_FLAG(rotation_flags, node_index))
		{
			for (frame_index = 0; frame_index<frame_count; frame_index++)
			{
				long actor_frame_index = animation_type==_animation_base ? frame_index : frame_index + 1;

				copy_rotation(&intermediate_actor->frames.elements[actor_frame_index].nodes.elements[node_index].orientation.rotation, animated_rotation_data, &first_frame->nodes.elements[node_index].orientation.rotation, animation_type);

				/* the shorter way from the frame before */
				if (frame_index>0 && quaternions_dot(animated_rotation_data - 1, animated_rotation_data)<0.0f)
				{
					animated_rotation_data->v.i = -animated_rotation_data->v.i;
					animated_rotation_data->v.j = -animated_rotation_data->v.j;
					animated_rotation_data->v.k = -animated_rotation_data->v.k;
					animated_rotation_data->w = -animated_rotation_data->w;
				}

				match_vassert(THIS_FILE, 1658, rotation_is_valid(animated_rotation_data), csnzprintf(temporary, sizeof(temporary),
					"%s: assert_valid_real_quaternion(%f, %f, %f / %f)", "animated_rotation_data", animated_rotation_data->v.i, animated_rotation_data->v.j, animated_rotation_data->v.k, animated_rotation_data->w));
				animated_rotation_data++;
				match_assert(THIS_FILE, 1660, (long)animated_rotation_data-(long)animated_rotation_data_start <= animated_rotation_size);
			}
		}
	}
	match_assert(THIS_FILE, 1664, (byte*)animated_rotation_data == (byte*)animated_translation_data);

	for (node_index = 0; node_index<node_count; node_index++)
	{
		if (BIT_VECTOR_TEST_FLAG(translation_flags, node_index))
		{
			for (frame_index = 0; frame_index<frame_count; frame_index++)
			{
				long actor_frame_index = animation_type==_animation_base ? frame_index : frame_index + 1;
				real_point3d const *first_translation = &first_frame->nodes.elements[node_index].orientation.translation;
				real_point3d const *translation = &intermediate_actor->frames.elements[actor_frame_index].nodes.elements[node_index].orientation.translation;

				if (animation_type==_animation_overlay)
				{
					animated_translation_data->x = translation->x - first_translation->x;
					animated_translation_data->y = translation->y - first_translation->y;
					animated_translation_data->z = translation->z - first_translation->z;
				}
				else
				{
					*animated_translation_data = *translation;
				}
				match_assert_valid_real_point3d(THIS_FILE, 1678, animated_translation_data);
				animated_translation_data++;
			}
		}
	}
	match_assert(THIS_FILE, 1683, (byte*)animated_translation_data == (byte*)animated_scale_data);

	for (node_index = 0; node_index<node_count; node_index++)
	{
		if (BIT_VECTOR_TEST_FLAG(scale_flags, node_index))
		{
			for (frame_index = 0; frame_index<frame_count; frame_index++)
			{
				long actor_frame_index = animation_type==_animation_base ? frame_index : frame_index + 1;
				real scale = intermediate_actor->frames.elements[actor_frame_index].nodes.elements[node_index].orientation.scale;

				if (animation_type==_animation_overlay)
				{
					scale /= first_frame->nodes.elements[node_index].orientation.scale;
				}
				*animated_scale_data = scale;
				match_vassert(THIS_FILE, 1697, valid_real(*animated_scale_data), csnzprintf(temporary, sizeof(temporary),
					"%s: assert_valid_real(0x%08X %f)", "*animated_scale_data", *(long *)animated_scale_data, *animated_scale_data));
				animated_scale_data++;
			}
		}
	}
	match_assert(THIS_FILE, 1702, (byte*)animated_scale_data - (byte*)animation_header == total_animated_data_size);

	return true;
}
