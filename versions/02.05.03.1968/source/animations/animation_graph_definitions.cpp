/* ---------- headers */

#include "cseries/cseries.h"
#include "animations/animation_graph_definitions.h"
#include "animations/animation_navigator.h"
#include "cache/cache_files.h"
#include "cseries/cseries_errors.h"
#include "math/random_math.h"
#include "math/real_math.h"
#include "models/model_animation_definitions.h"
#include "models/model_animations.h"
#include "models/models.h"
#include "models/render_model_definitions.h"
#include "models/render_models.h"
#include "tag_files/string_ids.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

#include <math.h>

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\animations\\animation_graph_definitions.cpp"

/* ---------- macros */

#define ANIMATION2_FIND_NAME(reference, list, block, type, name, begin_index) \
	(reference).internal_use_the_macros_instead_of_this_function_to_find_name(list, true, block, sizeof(type), 0, name, begin_index)

#define animation_get_default_data(animation) ((animation)->default_data.address)

#define TEST_NODE_FLAG(flags, node_index) (BIT_VECTOR_TEST_FLAG(flags, node_index))

/* ---------- code */

c_indexing_reference c_animation2_graph_definition::mode_find_weapon_type(long mode_index, string_id name) const
{
	c_indexing_reference reference;

	if (mode_index != NONE)
	{
		c_animation2_mode_definition *mode = get_mode(mode_index);

		ANIMATION2_FIND_NAME(reference, &mode->m_weapon_type_list, &m_weapon_types, c_animation2_weapon_type_definition, name, 0);
	}

	return reference;
}

c_indexing_reference c_animation2_graph_definition::mode_find_weapon_class(long mode_index, string_id name) const
{
	c_indexing_reference reference;

	if (mode_index != NONE)
	{
		c_animation2_mode_definition *mode = get_mode(mode_index);

		ANIMATION2_FIND_NAME(reference, &mode->m_weapon_class_list, &m_weapon_classes, c_animation2_weapon_class_definition, name, 0);
	}

	return reference;
}

long c_animation2_graph_definition::rig_find_weapon_class(long rig_index, string_id name) const
{
	long result = NONE;

	if (rig_index != NONE)
	{
		c_animation2_rig_definition *rig = get_rig(rig_index);
		c_indexing_reference reference;

		ANIMATION2_FIND_NAME(reference, &rig->m_weapon_class_list, &m_weapon_classes, c_animation2_weapon_class_definition, name, 0);
		result = reference.get_value();
	}

	return result;
}

long c_animation2_graph_definition::rig_find_weapon_type(long rig_index, string_id name) const
{
	long result = NONE;

	if (rig_index != NONE)
	{
		c_animation2_rig_definition *rig = get_rig(rig_index);
		c_indexing_reference reference;

		ANIMATION2_FIND_NAME(reference, &rig->m_weapon_type_list, &m_weapon_types, c_animation2_weapon_type_definition, name, 0);
		return reference.get_value();
	}

	return result;
}

long c_animation2_graph_definition::rig_find_mode(long rig_index, string_id name) const
{
	long result = NONE;

	if (rig_index != NONE)
	{
		c_animation2_rig_definition *rig = get_rig(rig_index);
		c_indexing_reference reference;

		ANIMATION2_FIND_NAME(reference, &rig->m_mode_list, &m_modes, c_animation2_mode_definition, name, 0);
		result = reference.get_value();
	}

	return result;
}

long c_animation2_graph_definition::state_find_impulse(long state_index, string_id impulse_name) const
{
	match_assert(THIS_FILE, 0x140, (impulse_name != _string_id_invalid) && (impulse_name != _string_id_empty_string));

	long result = NONE;

	if (state_index != NONE)
	{
		c_animation2_state_definition *state = get_state(state_index);

		match_assert(THIS_FILE, 0x146, state);

		if (impulse_name == _string_id_default)
		{
			result = state->m_default_impulse_index;
		}
		else
		{
			c_indexing_reference reference;

			ANIMATION2_FIND_NAME(reference, get_indexing_list(state->m_impulse_list_index), &m_impulses, c_animation2_impulse_definition, impulse_name, 0);
			result = reference.get_value();
		}
	}

	return result;
}

long c_animation2_graph_definition::state_find_transition(long state_index, string_id mode_name, string_id state_name) const
{
	long result = NONE;

	if (state_index != NONE)
	{
		c_animation2_state_definition *state = get_state(state_index);
		c_animation2_transition_definition *transition;

		if (state_name == m_default_state_name && state->m_transition_hub_index != NONE)
		{
			transition = get_transition(state->m_transition_hub_index);

			if (transition->m_mode_name == mode_name)
			{
				result = state->m_transition_hub_index;
			}
		}

		if (result == NONE && state->m_transition_list_index != NONE)
		{
			c_indexing_reference reference;
			long begin_index;

			for (begin_index = 0; begin_index != NONE; begin_index = reference.get_offset())
			{
				ANIMATION2_FIND_NAME(reference, get_indexing_list(state->m_transition_list_index), &m_transitions, c_animation2_transition_definition, state_name, 0);

				if (reference.get_value() != NONE)
				{
					transition = get_transition(reference.get_value());

					if (transition->m_mode_name == mode_name)
					{
						result = reference.get_value();
						break;
					}
				}
			}
		}
	}

	return result;
}

long c_animation2_graph_definition::mode_find_state(long mode_index, string_id name) const
{
	long result = NONE;

	if (mode_index != NONE)
	{
		c_animation2_mode_definition *mode = get_mode(mode_index);
		c_indexing_reference reference;

		ANIMATION2_FIND_NAME(reference, &mode->m_state_list, &m_states, c_animation2_state_definition, name, 0);
		result = reference.get_value();
	}

	return result;
}

long c_animation2_graph_definition::rig_find_parallel_impulse(long rig_index, string_id impulse_name) const
{
	long result = NONE;

	if (rig_index != NONE)
	{
		c_animation2_rig_definition *rig = get_rig(rig_index);
		c_indexing_reference reference;

		ANIMATION2_FIND_NAME(reference, &rig->m_parallel_impulse_list, &m_impulses, c_animation2_impulse_definition, impulse_name, 0);
		result = reference.get_value();
	}

	return result;
}

long c_animation2_graph_definition::mode_find_parallel_impulse(long mode_index, string_id impulse_name) const
{
	long result = NONE;

	if (mode_index != NONE)
	{
		c_animation2_mode_definition *mode = get_mode(mode_index);
		c_indexing_reference reference;

		ANIMATION2_FIND_NAME(reference, &mode->m_parallel_impulse_list, &m_impulses, c_animation2_impulse_definition, impulse_name, 0);
		result = reference.get_value();
	}

	return result;
}

long c_animation2_mode_definition::acceleration_impulse_index(long index) const
{
	match_assert(THIS_FILE, 0x57b, index >= 0);
	match_assert(THIS_FILE, 0x57c, index < k_total_acceleration_impulses);

	return m_acceleration_impulse_indices[index];
}

long c_animation2_graph_definition::transition_find_impulse(long transition_index, string_id name) const
{
	match_assert(THIS_FILE, 0x585, (name != _string_id_invalid) && (name != _string_id_empty_string));

	long result = NONE;

	if (transition_index != NONE)
	{
		c_animation2_transition_definition *transition = get_transition(transition_index);

		match_assert(THIS_FILE, 0x58b, transition);

		if (name == _string_id_default)
		{
			result = transition->m_default_impulse_index;
		}
		else
		{
			c_indexing_reference reference;

			ANIMATION2_FIND_NAME(reference, get_indexing_list(transition->m_impulse_list_index), &m_impulses, c_animation2_impulse_definition, name, 0);
			result = reference.get_value();
		}
	}

	return result;
}

long c_animation2_impulse_definition::get_animation_index(c_animation2_weapon_navigator const *weapon) const
{
	match_assert(THIS_FILE, 0x614, !((m_type_child == _impulse_child_invalid_type) && (m_type_child == _impulse_child_blend_type)));

	long *child_index;

	if (weapon)
	{
		child_index = get_pointer_to_child_index(weapon->m_weapon_class.get_offset(), weapon->m_weapon_type.get_offset());
	}
	else
	{
		child_index = get_pointer_to_child_index(0, 0);
	}

	return child_index == NULL ? NONE : *child_index;
}

long c_animation2_impulse_definition::get_animation_index_by_offsets(long weapon_class_offset, long weapon_type_offset) const
{
	match_assert(THIS_FILE, 0x641, m_type_child != _impulse_child_invalid_type);
	match_assert(THIS_FILE, 0x642, m_type_child != _impulse_child_blend_type);

	long *child_index = get_pointer_to_child_index(weapon_class_offset, weapon_type_offset);

	return child_index == NULL ? 0 : *child_index;
}

long *c_animation2_impulse_definition::get_pointer_to_child_index(long weapon_class_offset, long weapon_type_offset) const
{
	match_assert(THIS_FILE, 0x64c, m_type_child != _impulse_child_invalid_type);

	long *result = NULL;
	long offset;

	switch (m_type_animation)
	{
	case _impulse_animation_invalid_type:
		match_assert(THIS_FILE, 0x653, m_type_child == _impulse_child_blend_type);
		match_assert(THIS_FILE, 0x654, weapon_class_offset == weapon_type_offset);
		offset = weapon_class_offset;
		break;
	case _impulse_animation_weaponless_type:
		offset = 0;
		break;
	case _impulse_animation_weaponclass_type:
		offset = weapon_class_offset;
		break;
	case _impulse_animation_weapontype_type:
		offset = weapon_type_offset;
		break;
	default:
		error(_error_immediate, "impulse has invalid animation type");
		break;
	}

	if (offset >= 0 && offset < m_child_list.m_elements.count)
	{
		result = m_child_list.get_element(offset);
	}

	return result;
}

long c_animation2_graph_definition::impulse_find_impulse(long impulse_index, string_id blend_name) const
{
	match_assert(THIS_FILE, 0x671, (blend_name != _string_id_invalid) || (blend_name != _string_id_empty_string));

	long result = NONE;

	if (impulse_index != NONE)
	{
		c_animation2_impulse_definition *impulse = get_impulse(impulse_index);
		c_indexing_reference reference;

		ANIMATION2_FIND_NAME(reference, &impulse->m_child_list, &m_impulses, c_animation2_impulse_definition, blend_name, 0);
		result = reference.get_value();
	}

	return result;
}

long c_animation2_graph_definition::impulse_get_blend_screen(long impulse_index, c_animation2_weapon_navigator const *const weapon) const
{
	long result = NONE;
	c_animation2_impulse_definition *impulse = get_impulse(impulse_index);

	if (impulse)
	{
		if (impulse->m_type_animation == _impulse_animation_weaponless_type)
		{
			result = impulse->m_blend_screen_index;
		}
		else if (impulse->m_blend_screen_index != NONE && weapon && weapon->m_weapon_class.get_offset() != NONE)
		{
			c_indexing_list_definition *list = get_indexing_list(impulse->m_blend_screen_index);

			result = *list->get_element(weapon->m_weapon_class.get_offset());
		}
	}

	return result;
}

long c_animation2_graph_definition::impulse_get_animation(long impulse_index, c_animation2_weapon_navigator const *weapon) const
{
	long result = NONE;
	c_animation2_impulse_definition *impulse = get_impulse(impulse_index);

	if (impulse)
	{
		result = impulse->get_animation_index(weapon);
	}

	return result;
}

void c_animation2_rig_definition::node_matrices_from_orientations(real_matrix4x3 *node_matrices, real_orientation const *node_orientations, real_point3d const *origin, real_vector3d const *forward, real_vector3d const *up)
{
	real_matrix4x3 root_matrix;

	matrix4x3_from_point_and_vectors(&root_matrix, origin, forward, up);

	if (m_nodes.count > 0)
	{
		long node_stack[MAXIMUM_NODES_PER_MODEL];
		long read_index = 0;
		long write_index = 1;

		node_stack[0] = 0;

		while (read_index != write_index)
		{
			long node_index = node_stack[read_index++];
			animation_graph_node const *node = get_node(node_index);
			real_matrix4x3 const *parent_matrix = node_index == 0 ? &root_matrix : &node_matrices[node->parent_node_index];
			real_matrix4x3 orientation_matrix;

			matrix4x3_from_orientation(&orientation_matrix, &node_orientations[node_index]);
			matrix4x3_multiply(parent_matrix, &orientation_matrix, &node_matrices[node_index]);

			if (node->next_sibling_node_index != NONE)
			{
				match_assert(THIS_FILE, 0x6cd, write_index<MAXIMUM_NODES_PER_MODEL);
				node_stack[write_index++] = node->next_sibling_node_index;
			}

			if (node->first_child_node_index != NONE)
			{
				match_assert(THIS_FILE, 0x6d3, write_index<MAXIMUM_NODES_PER_MODEL);
				node_stack[write_index++] = node->first_child_node_index;
			}
		}
	}
}

bool c_animation2_rig_definition::build_model_mapping_table(long model_index, long *mapping_table)
{
	render_model_definition const *model = (render_model_definition const *)tag_get(RENDER_MODEL_DEFINITION_TAG, model_index);
	bool success = true;
	long model_node_index;

	for (model_node_index = 0; model_node_index < model->nodes.count; model_node_index++)
	{
		render_model_node const *model_node = TAG_BLOCK_GET_ELEMENT(&model->nodes, model_node_index, render_model_node const);
		long matching_animation_graph_node_index = NONE;

		for (long animation_graph_node_index = 0; animation_graph_node_index < m_nodes.count; animation_graph_node_index++)
		{
			animation_graph_node const *animation_graph_node = get_node(animation_graph_node_index);

			if (model_node->name.m_id == animation_graph_node->name.m_id)
			{
				matching_animation_graph_node_index = animation_graph_node_index;
				break;
			}
		}

		mapping_table[model_node_index] = matching_animation_graph_node_index;

		if (matching_animation_graph_node_index == NONE)
		{
			static bool warn_about_missing_nodes = true;

			if (warn_about_missing_nodes)
			{
				error(_error_silent, "### WARNING first-person model %s node %s couldn't find a matching node in animation rig and will animate incorrectly!",
					tag_get_name(model_index), model_node->name.get_string());
				warn_about_missing_nodes = false;
			}
		}
	}

	return success;
}

long c_animation2_rig_definition::find_animation(string_id name)
{
	long result = NONE;
	long animation_index;

	for (animation_index = 0; animation_index < m_animations.count; animation_index++)
	{
		animation const *animation = get_animation(animation_index);

		if (name == animation->name.m_id)
		{
			result = animation_index;
			break;
		}
	}

	return result;
}

void c_animation2_rig_definition::animation_get_blend_screen_node_orientations(long animation_index, real yaw, real pitch, animation_aiming_screen_bounds const *blend_screen, real_orientation *node_orientations) const
{
	real direction_width = blend_screen->positive_yaw_frame_count + blend_screen->negative_yaw_frame_count + 1;
	real elevation_width = blend_screen->positive_pitch_frame_count + blend_screen->negative_pitch_frame_count + 1;

	if (false)
	{
		animation const *animation = get_animation(animation_index);
		long expected_frame_count = direction_width * elevation_width;

		match_assert(THIS_FILE, 0x75f, animation->frame_count==expected_frame_count);
	}

	real delta = yaw < 0.0f ? blend_screen->negative_yaw_delta : blend_screen->positive_yaw_delta;
	real real_direction_index = delta < k_real_epsilon ? 0.0f : yaw / delta;

	if (real_direction_index > blend_screen->positive_yaw_frame_count)
	{
		real_direction_index = blend_screen->positive_yaw_frame_count;
	}

	if (real_direction_index < -blend_screen->negative_yaw_frame_count)
	{
		real_direction_index = -blend_screen->negative_yaw_frame_count;
	}

	real_direction_index += blend_screen->negative_yaw_frame_count;

	delta = pitch < 0.0f ? blend_screen->negative_pitch_delta : blend_screen->positive_pitch_delta;
	real real_elevation_index = delta < k_real_epsilon ? 0.0f : pitch / delta;

	if (real_elevation_index > blend_screen->positive_pitch_frame_count)
	{
		real_elevation_index = blend_screen->positive_pitch_frame_count;
	}

	if (real_elevation_index < -blend_screen->negative_pitch_frame_count)
	{
		real_elevation_index = -blend_screen->negative_pitch_frame_count;
	}

	real_elevation_index += blend_screen->negative_pitch_frame_count;

	match_assert(THIS_FILE, 0x77e, (real_direction_index >= 0.0f) && (real_direction_index <= direction_width-1));
	match_assert(THIS_FILE, 0x77f, (real_elevation_index >= 0.0f) && (real_elevation_index <= elevation_width-1));

	{
		real lower_elevation = floor(real_elevation_index);
		real upper_elevation = real_elevation_index < elevation_width - 1.0f ? lower_elevation + 1.0f : lower_elevation;
		real lower_frame_index = lower_elevation * direction_width + real_direction_index;
		real upper_frame_index = upper_elevation * direction_width + real_direction_index;
		real interpolation_fraction = upper_elevation - real_elevation_index;
		animation const *animation = get_animation(animation_index);

		lower_frame_index = PIN(lower_frame_index, 0.0f, animation->frame_count - 1.0f);
		upper_frame_index = PIN(upper_frame_index, 0.0f, animation->frame_count - 1.0f);

		if (lower_frame_index != upper_frame_index)
		{
			animation_get_node_orientations(animation_index, lower_frame_index, interpolation_fraction, NULL, node_orientations);
			animation_get_node_orientations(animation_index, upper_frame_index, 1.0f - interpolation_fraction, NULL, node_orientations);

			struct animation const *animation = get_animation(animation_index);
			long node_index;

			for (node_index = 0; node_index < animation->node_count; node_index++)
			{
				approximate_quaternion_normalize(&node_orientations[node_index].rotation);
			}
		}
		else
		{
			animation_get_node_orientations(animation_index, lower_frame_index, 1.0f, NULL, node_orientations);
		}
	}
}

void c_animation2_rig_definition::animation_get_node_orientations(long animation_index, real frame_time, real scale, render_model_definition const *const render_model, real_orientation *node_orientations) const
{
	if (animation_index != NONE &&
		(!render_model || m_node_list_checksum == render_model->node_list_checksum || !m_node_list_checksum || !render_model->node_list_checksum))
	{
		animation const *animation = get_animation(animation_index);
		bool compressed = animation_is_compressed(animation);
		real interpolation_fraction = fmodf(frame_time, 1.0f);
		byte *default_data = (byte *)animation_get_default_data(animation);
		long frame_time_floor = real_to_long_floor(frame_time);
		byte *data_floor = (byte *)animation_get_frame_data(animation, (short)frame_time_floor);
		long frame_time_ceiling = frame_time_floor < animation->frame_count - 1 ? real_to_long_ceiling(frame_time) : 0;
		byte *data_ceiling = (byte *)animation_get_frame_data(animation, (short)frame_time_ceiling);
		long adjusted_rotation_node_index = 0;
		long adjusted_translation_node_index = 0;
		long adjusted_scale_node_index = 0;
		long animation_node_index;
		long target_node_index;
		unsigned long nodes_with_rotation_flags;
		unsigned long nodes_with_translation_flags;
		unsigned long nodes_with_scale_flags;

		for (animation_node_index = 0; animation_node_index < animation->node_count; animation_node_index++)
		{
			nodes_with_rotation_flags = TEST_NODE_FLAG(animation->nodes_with_rotation_flags, animation_node_index);
			nodes_with_translation_flags = TEST_NODE_FLAG(animation->nodes_with_translation_flags, animation_node_index);
			nodes_with_scale_flags = TEST_NODE_FLAG(animation->nodes_with_scale_flags, animation_node_index);
			target_node_index = animation_node_index;

			if (target_node_index == MAXIMUM_NODES_PER_MODEL)
			{
				if (!compressed)
				{
					if (nodes_with_rotation_flags)
					{
						data_floor += sizeof(compressed_quaternion_8byte);
						data_ceiling += sizeof(compressed_quaternion_8byte);
					}
					else if (animation->type == _animation_base)
					{
						default_data += sizeof(compressed_quaternion_8byte);
					}

					if (nodes_with_translation_flags)
					{
						data_floor += sizeof(real_point3d);
						data_ceiling += sizeof(real_point3d);
					}
					else if (animation->type == _animation_base)
					{
						default_data += sizeof(real_point3d);
					}

					if (nodes_with_scale_flags)
					{
						data_floor += sizeof(real);
						data_ceiling += sizeof(real);
					}
					else if (animation->type == _animation_base)
					{
						default_data += sizeof(real);
					}
				}
				else
				{
					if (nodes_with_rotation_flags)
					{
						adjusted_rotation_node_index++;
					}

					if (nodes_with_translation_flags)
					{
						adjusted_translation_node_index++;
					}

					if (nodes_with_scale_flags)
					{
						adjusted_scale_node_index++;
					}
				}

				continue;
			}

			real_orientation *orientation = &node_orientations[target_node_index];

			if (nodes_with_rotation_flags)
			{
				real_quaternion rotation;

				if (compressed)
				{
					animation_get_keyframe_rotation(animation, frame_time, (short)adjusted_rotation_node_index++, (short)animation_node_index, &rotation);
				}
				else
				{
					real_quaternion rotation_floor;
					real_quaternion rotation_ceiling;

					quaternion_decompress_8byte((compressed_quaternion_8byte *)data_floor, &rotation_floor);
					data_floor += sizeof(compressed_quaternion_8byte);
					quaternion_decompress_8byte((compressed_quaternion_8byte *)data_ceiling, &rotation_ceiling);
					data_ceiling += sizeof(compressed_quaternion_8byte);
					quaternions_interpolate(&rotation_floor, &rotation_ceiling, interpolation_fraction, &rotation);
				}

				if (animation->type == _animation_overlay)
				{
					quaternions_interpolate(global_identity_quaternion, &rotation, scale, &rotation);
					quaternions_multiply(&orientation->rotation, &rotation, &orientation->rotation);
				}
				else
				{
					orientation->rotation = rotation;
				}
			}
			else if (animation->type == _animation_base)
			{
				if (compressed)
				{
					approximate_quaternion_decompress_6byte_renormalized((compressed_quaternion_6byte *)((compressed_quaternion_8byte *)(data_floor + ((animation_compression_table_of_contents *)data_floor)->rotation_first_frame_data_offset) + (animation_node_index - adjusted_rotation_node_index)), &orientation->rotation);
				}
				else
				{
					quaternion_decompress_8byte((compressed_quaternion_8byte *)default_data, &orientation->rotation);
					default_data += sizeof(compressed_quaternion_8byte);
				}
			}

			if (nodes_with_translation_flags)
			{
				real_point3d translation;

				if (compressed)
				{
					animation_get_keyframe_translation(render_model, (short)target_node_index, animation, frame_time, (short)adjusted_translation_node_index++, (short)animation_node_index, &translation);
				}
				else
				{
					real_point3d translation_floor = *(real_point3d *)data_floor;
					data_floor += sizeof(real_point3d);
					real_point3d translation_ceiling = *(real_point3d *)data_ceiling;
					data_ceiling += sizeof(real_point3d);

					translation.x = (1.0f - interpolation_fraction) * translation_floor.x + translation_ceiling.x * interpolation_fraction;
					translation.y = (1.0f - interpolation_fraction) * translation_floor.y + translation_ceiling.y * interpolation_fraction;
					translation.z = (1.0f - interpolation_fraction) * translation_floor.z + translation_ceiling.z * interpolation_fraction;
				}

				if (animation->type == _animation_overlay)
				{
					orientation->translation.x += scale * translation.x;
					orientation->translation.y += scale * translation.y;
					orientation->translation.z += scale * translation.z;
				}
				else
				{
					orientation->translation = translation;
				}
			}
			else if (animation->type == _animation_base)
			{
				if (compressed)
				{
					if (render_model && animation->type != _animation_overlay)
					{
						render_model_node *node = TAG_BLOCK_GET_ELEMENT(&render_model->nodes, target_node_index, render_model_node);

						orientation->translation = node->default_translation;
					}
				}
				else
				{
					orientation->translation = *(real_point3d *)default_data;
					default_data += sizeof(real_point3d);
				}
			}

			if (nodes_with_scale_flags)
			{
				real node_scale;

				if (compressed)
				{
					animation_get_keyframe_scale(animation, frame_time, (short)adjusted_scale_node_index++, (short)animation_node_index, &node_scale);
				}
				else
				{
					real scale_floor = *(real *)data_floor;
					data_floor += sizeof(real);
					real scale_ceiling = *(real *)data_ceiling;
					data_ceiling += sizeof(real);

					node_scale = (1.0f - interpolation_fraction) * scale_floor + scale_ceiling * interpolation_fraction;
				}

				if (animation->type == _animation_overlay)
				{
					/* an original bug: the scale of the node is used where the scale of the animation was meant */
					real unscaled = 1.0f - node_scale;

					orientation->scale *= node_scale * node_scale + unscaled;
				}
				else
				{
					orientation->scale = node_scale;
				}
			}
			else if (animation->type == _animation_base)
			{
				if (compressed)
				{
					orientation->scale = 1.0f;
				}
				else
				{
					orientation->scale = *(real *)default_data;
					default_data += sizeof(real);
				}
			}
		}

		match_assert(THIS_FILE, 0x8d3, compressed || (byte *)data_floor-(byte *)animation_get_frame_data(animation, ((long)frame_time))==animation->frame_size);

		if (animation->type == _animation_base)
		{
			match_assert(THIS_FILE, 0x8d6, compressed || (byte *)default_data-(byte *)animation_get_default_data(animation)==animation->default_data.size);
		}
	}
	else if (render_model)
	{
		model_get_node_orientations(render_model, node_orientations);
	}
}

void c_animation2_rig_definition::animation_get_root_matrix(long animation_index, real frame_time, render_model_definition const *render_model, real_matrix4x3 *matrix) const
{
	real_orientation node_orientations[MAXIMUM_NODES_PER_MODEL];

	animation_get_node_orientations(animation_index, frame_time, 1.0f, render_model, node_orientations);
	matrix4x3_from_point_and_quaternion(matrix, &node_orientations[0].translation, &node_orientations[0].rotation);
}

void c_animation2_rig_definition::animation_get_root_velocity(long animation_index, real frame_time, render_model_definition const *render_model, real_vector3d *velocity) const
{
	real_orientation previous_node_orientations[MAXIMUM_NODES_PER_MODEL];
	real_orientation current_node_orientations[MAXIMUM_NODES_PER_MODEL];

	if (frame_time == 0.0f)
	{
		frame_time += 1.0f;
	}

	animation_get_node_orientations(animation_index, frame_time, 1.0f, render_model, current_node_orientations);
	animation_get_node_orientations(animation_index, frame_time - 1.0f, 1.0f, render_model, previous_node_orientations);
	vector_from_points3d(&previous_node_orientations[0].translation, &current_node_orientations[0].translation, velocity);
}

long c_animation2_rig_definition::animation_choose_random_permutation(long animation_index, bool affects_game_state)
{
	long result = animation_index;

	if (animation_index != NONE)
	{
		animation const *animation = get_animation(animation_index);

		if (animation->runtime_parent_animation_index != NONE)
		{
			real random_value = affects_game_state ?
				_real_random(get_global_random_seed_address(), THIS_FILE, 0x913) :
				_real_random(get_global_local_random_seed_address(), THIS_FILE, 0x913);
			long permutation_index = animation->runtime_parent_animation_index;

			while (permutation_index != NONE)
			{
				animation = get_animation(permutation_index);

				if (random_value <= animation->runtime_normalized_weight)
				{
					break;
				}

				permutation_index = animation->next_animation_index;
			}

			result = permutation_index;
		}
	}

	return result;
}
