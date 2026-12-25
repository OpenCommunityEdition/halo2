/* ---------- headers */

#include "cseries/cseries.h"
#include "models/model_animation_definitions.h"
#include "models/model_animations.h"
#include "tag_files/string_ids.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\models\\model_animation_definitions.cpp"

/* ---------- globals */

string_id damage_type_string_id_list[NUMBER_OF_ANIMATION_DAMAGE_TYPES] =
{
	_string_id_s_ping,
	_string_id_h_ping,
	_string_id_s_kill,
	_string_id_h_kill
};

string_id damage_direction_string_id_list[NUMBER_OF_ANIMATION_DAMAGE_DIRECTIONS] =
{
	_string_id_front,
	_string_id_left,
	_string_id_right,
	_string_id_back
};

/* ---------- public code */

void *animation_get_frame_data(animation const *animation, short frame_index)
{
	bool compressed = TEST_FLAG(animation->flags, _animation_compressed_bit) && hs_model_animation_compression_enabled;
	byte *data = (byte *)tag_data_get_pointer(&animation->data, 0, 0);

	match_assert(THIS_FILE, 1665, animation);
	match_assert(THIS_FILE, 1666, frame_index>=0 && frame_index<animation->frame_count);

	if (compressed)
	{
		data += animation->compressed_data_offset;
	}
	else
	{
		data += frame_index * animation->frame_size;
	}

	return data;
}

void *animation_get_frame_info(animation const *animation, short frame_index, short size)
{
	match_assert(THIS_FILE, 1686, frame_index>=0 && frame_index<animation->frame_count);

	return tag_data_get_pointer(&animation->frame_info, frame_index * size, size);
}

animation *animation_graph_get_animation(animation_graph const *animation_graph, short animation_index)
{
	match_assert(THIS_FILE, 1752, animation_graph != NULL);

	animation *result = NULL;

	if (animation_index != NONE)
	{
		match_assert(THIS_FILE, 1761, animation_index >= 0);
		match_assert(THIS_FILE, 1762, animation_index < animation_graph->animations.count);

		result = TAG_BLOCK_GET_ELEMENT(&animation_graph->animations, animation_index, animation);
	}

	return result;
}
