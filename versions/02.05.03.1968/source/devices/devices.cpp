/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include "animations/animation_navigator.h"
#include "devices/device_controls.h"
#include "devices/device_definitions.h"
#include "devices/device_machines.h"
#include "devices/devices.h"
#include "editor/editor_stubs.h"
#include "effects/effects.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "models/model_definitions.h"
#include "models/render_model_definitions.h"
#include "objects/objects.h"
#include "render/old_render_debug.h"
#include "saved_games/game_state.h"
#include "scenario/scenario.h"
#include "sound/sound_definitions.h"
#include "tag_files/string_ids.h"
#include "tag_files/tag_groups.h"

#include <math.h>
#include <stdio.h>

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\devices\\devices.cpp"

enum
{
	MAXIMUM_DEVICE_GROUPS_PER_MAP = 1024,
	MAXIMUM_DEVICE_GROUPS_IN_EDITOR = 5120
};

/* ---------- prototypes */

static short device_group_new(real desired_value, unsigned long flags);
static void device_group_delete(short device_group_index);
void create_initial_device_groups(void);

/* ---------- globals */

s_data_array *device_groups_data;
bool device_groups_non_gamestate;
bool debug_objects_devices;

/* ---------- public code */

void devices_initialize(void)
{
	if (game_in_editor())
	{
		device_groups_data = data_new("device groups", MAXIMUM_DEVICE_GROUPS_IN_EDITOR, sizeof(device_group_datum));
		device_groups_non_gamestate = true;
	}
	else
	{
		device_groups_data = game_state_data_new("device groups", MAXIMUM_DEVICE_GROUPS_PER_MAP, sizeof(device_group_datum));
		device_groups_non_gamestate = false;
	}

	match_assert(THIS_FILE, 76, device_groups_data);
}

void devices_dispose(void)
{
	if (device_groups_non_gamestate)
	{
		if (device_groups_data)
		{
			data_dispose(device_groups_data);
			device_groups_data = NULL;
		}

		device_groups_non_gamestate = false;
	}
}

void devices_initialize_for_new_map(void)
{
	data_make_valid(device_groups_data);
	create_initial_device_groups();
}

void devices_dispose_from_old_map(void)
{
	data_make_invalid(device_groups_data);
}

bool device_new(long device_index)
{
	device_datum *device = device_get(device_index);
	device_definition const *device_definition = device_definition_get(device->definition_index);

	device->device.position_group_index = NONE;
	device->device.power_group_index = NONE;

	return true;
}

void device_delete(long device_index)
{
	device_datum const *device = device_get(device_index);

	device_group_delete(device->device.power_group_index);
	device_group_delete(device->device.position_group_index);
}

bool device_update(long device_index)
{
	device_datum *device = device_get(device_index);
	device_definition const *device_definition = device_definition_get(device->definition_index);
	bool result = false;

	if (device->device.power_group_index != NONE)
	{
		device_group_datum const *power_group = device_group_get(device->device.power_group_index);

		if (power_group->desired_value != device->device.power || device->device.power_velocity != 0.0f)
		{
			real old_power = device->device.power;

			if (!accelerate_to_position(
				&device->device.power,
				&device->device.power_velocity,
				power_group->desired_value,
				device_definition->device.runtime_maximum_power_acceleration,
				device_definition->device.runtime_maximum_power_velocity,
				0.0f,
				1.0f,
				false))
			{
				result = true;
			}

			if (old_power != device->device.power)
			{
				SET_FLAG(device->device.flags, _device_animation_changed_bit, true);
			}
		}
	}

	if (device->device.position_group_index != NONE)
	{
		device_group_datum const *position_group = device_group_get(device->device.position_group_index);

		if (position_group->desired_value == device->device.position && device->device.position_velocity == 0.0f)
		{
			device->device.delay_ticks = 0;
		}
		else
		{
			real maximum_acceleration = device->device.power * device_definition->device.runtime_maximum_powered_position_acceleration +
				(1.0f - device->device.power) * device_definition->device.runtime_maximum_depowered_position_acceleration;
			real maximum_velocity = device->device.power * device_definition->device.runtime_maximum_powered_position_velocity +
				(1.0f - device->device.power) * device_definition->device.runtime_maximum_depowered_position_velocity;
			bool positive = device->device.position_velocity > 0.0f;

			if (device->device.delay_ticks >= device_definition->device.runtime_delay_ticks ||
				device->device.position != 0.0f ||
				position_group->desired_value < device->device.position)
			{
				real old_velocity = device->device.position_velocity;
				real old_position = device->device.position;

				if (fabs(device->device.position_velocity) > maximum_velocity)
				{
					device->device.position_velocity = positive ? maximum_velocity : -maximum_velocity;
				}

				if (accelerate_to_position(
					&device->device.position,
					&device->device.position_velocity,
					position_group->desired_value,
					maximum_acceleration,
					maximum_velocity,
					0.0f,
					1.0f,
					TEST_FLAG(device_definition->device.flags, _device_position_loops_bit)))
				{
					device_effect_new(device_index, positive ? device_definition->device.positive_stop_effect.index : device_definition->device.negative_stop_effect.index);
				}
				else
				{
					if (device->device.position_velocity != 0.0f && old_velocity * device->device.position_velocity <= 0.0f)
					{
						device_effect_new(device_index, device->device.position_velocity > old_velocity ? device_definition->device.positive_start_effect.index : device_definition->device.negative_start_effect.index);
					}
					result = true;
				}

				if (old_position != device->device.position)
				{
					SET_FLAG(device->device.flags, _device_animation_changed_bit, true);
				}
			}
			else
			{
				if (++device->device.delay_ticks == 1)
				{
					device_effect_new(device_index, device_definition->device.delay_effect.index);
				}
			}
		}
	}

	return result;
}

void device_export_function_values(long device_index)
{
	device_datum *device = device_get(device_index);
	device_definition const *device_definition = device_definition_get(device->definition_index);
	short function_index;

	for (function_index = 0; function_index < NUMBER_OF_INCOMING_OBJECT_FUNCTIONS; function_index++)
	{
		short function_mode = device_definition->device.function_modes[function_index];

		if (function_mode != _device_function_none)
		{
			real value = 0.0f;

			switch (function_mode)
			{
			case _device_function_power:
				value = device->device.power;
				break;
			case _device_function_change_in_power:
				if (device->device.power_velocity != 0.0f)
				{
					value = fabs(device->device.power_velocity) / device_definition->device.runtime_maximum_power_velocity;
				}
				break;
			case _device_function_position:
				value = device->device.position;
				break;
			case _device_function_change_in_position:
				if (device->device.position_velocity != 0.0f)
				{
					value = fabs(device->device.position_velocity) / device_definition->device.runtime_maximum_powered_position_velocity;
				}
				break;
			case _device_function_locked:
				if (device->device.power == 0.0f)
				{
					value = 1.0f;
				}

				if (device->object.type == _object_type_machine && device->device.position_group_index != NONE)
				{
					machine_datum const *machine = machine_get(device_index);
					device_group_datum const *device_group = device_group_get(machine->device.position_group_index);

					if (TEST_FLAG(machine->machine.flags, _machine_does_not_operate_automatically_bit) ||
						TEST_FLAG(machine->machine.flags, _machine_one_sided_bit))
					{
						value = 1.0f;
					}

					if (TEST_FLAG(device_group->flags, _device_group_can_change_only_once_bit) &&
						TEST_FLAG(device_group->flags, _device_group_changed_once_bit))
					{
						value = 1.0f;
					}

					if (machine->device.position == 1.0f ||
						TEST_FLAG(machine->machine.flags, _machine_never_appears_locked_bit))
					{
						value = 0.0f;
					}
				}
				break;
			case _device_function_delay:
				value = (device_definition->device.runtime_delay_ticks <= 0.0f || device->device.delay_ticks == device_definition->device.runtime_delay_ticks) ?
					0.0f : device->device.delay_ticks / device_definition->device.runtime_delay_ticks;
				break;
			}

			device->object.incoming_function_values[function_index] = value;
		}
	}
}

void device_preprocess_node_orientations(long device_index, real_orientation *node_orientations)
{
	device_datum const *device = device_get(device_index);
	device_definition const *device_definition = device_definition_get(device->definition_index);
	model_definition const *model_definition = model_definition_get(device_definition->object.model.index);
	render_model_definition const *render_model_definition = render_model_definition_get(model_definition->render_model.index);

	if (render_model_definition != NULL && device->object.animation.valid_graph())
	{
		c_animation2_rig_definition *rig;
		c_animation2_mode_definition *mode;
		c_animation2_impulse_navigator impulse_navigator;
		long impulse_index;
		long rig_impulse_index = 0;
		long mode_impulse_index = 0;
		bool impulse_found = false;

		device->object.animation.get_graph_classes(NULL, &rig);
		device->object.animation.get_stage_classes(&mode, NULL, NULL);

		do
		{
			impulse_found = false;

			if (rig_impulse_index < rig->m_impulse_list.m_elements.count)
			{
				impulse_index = *rig->m_impulse_list.get_element(rig_impulse_index);
				impulse_found = true;
				rig_impulse_index++;
			}

			if (!impulse_found && mode != NULL && mode_impulse_index < mode->m_impulse_list.m_elements.count)
			{
				impulse_index = *mode->m_impulse_list.get_element(mode_impulse_index);
				impulse_found = true;
				mode_impulse_index++;
			}

			if (impulse_found)
			{
				impulse_navigator.reset();
				impulse_navigator.set_impulse(&device->object.animation, NULL, impulse_index);

				switch (impulse_navigator.get_impulse_name(&device->object.animation))
				{
				case _string_id_position:
				{
					animation const *animation = impulse_navigator.get_animation(&device->object.animation);
					real position = TEST_FLAG(device->device.flags, _device_position_reversed_bit) ? 1.0f - device->device.position : device->device.position;
					real frame_index = TEST_FLAG(device_definition->device.flags, _device_position_loops_bit) ? animation->frame_count * position : (animation->frame_count - 1) * position;

					impulse_navigator.set_frame_time(frame_index);
					impulse_navigator.get_node_orientations(&device->object.animation, render_model_definition, 1.0f, node_orientations);
					break;
				}
				case _string_id_power:
				{
					animation const *animation = impulse_navigator.get_animation(&device->object.animation);

					impulse_navigator.set_frame_time(animation->frame_count * device->device.power);
					impulse_navigator.get_node_orientations(&device->object.animation, render_model_definition, 1.0f, node_orientations);
					break;
				}
				}
			}
		} while (impulse_found);
	}
}

void device_render_debug(long device_index)
{
	device_datum const *device = device_get(device_index);

	if (debug_objects_devices)
	{
		char string[512];
		real_point3d position;

		strcpy(string, "");
		sprintf(string + strlen(string), "power %.2f/vel %.2f", device->device.power, device->device.power_velocity);

		if (device->device.power_group_index != NONE)
		{
			sprintf(string + strlen(string), " (group %d desired %.2f)", DATUM_INDEX_TO_ABSOLUTE_INDEX(device->device.power_group_index), device_group_get(device->device.power_group_index)->desired_value);
		}

		sprintf(string + strlen(string), "|nposition %.2f/vel %.2f", device->device.position, device->device.position_velocity);

		if (device->device.position_group_index != NONE)
		{
			sprintf(string + strlen(string), " (group %d desired %.2f)", DATUM_INDEX_TO_ABSOLUTE_INDEX(device->device.position_group_index), device_group_get(device->device.position_group_index)->desired_value);
		}

		object_get_origin(device_index, &position);
		point_from_line3d(&position, global_up3d, 0.4f, &position);
		OLD_render_debug_string_at_point(&position, string, global_real_argb_white);
	}
}

bool device_set_desired_position(long device_index, real desired_value)
{
	bool success;

	if (device_index != NONE)
	{
		device_datum const *device = device_get(device_index);

		if (device->device.position_group_index != NONE)
		{
			success = device_group_set_desired_value(device->device.position_group_index, desired_value);
		}
		else
		{
			success = false;
		}
	}
	else
	{
		success = false;
	}

	return success;
}

real device_get_position(long device_index)
{
	real position;

	if (device_index != NONE)
	{
		device_datum const *device = device_get(device_index);

		position = device->device.position;
	}
	else
	{
		position = 0.0f;
	}

	return position;
}

void device_set_power(long device_index, real power)
{
	if (device_index != NONE)
	{
		device_datum *device = device_get(device_index);

		SET_FLAG(device->device.flags, _device_animation_changed_bit, true);
		device->device.power = power;
		device_group_set_desired_value(device->device.power_group_index, power);
	}
}

real device_get_power(long device_index)
{
	real power;

	if (device_index != NONE)
	{
		device_datum const *device = device_get(device_index);

		power = device->device.power;
	}
	else
	{
		power = 0.0f;
	}

	return power;
}

bool device_group_set_desired_value(short group_index, real desired_value)
{
	bool success = false;

	desired_value = PIN(desired_value, 0.0f, 1.0f);

	if (group_index != NONE)
	{
		device_group_datum *device_group = device_group_get(group_index);

		if (device_group->desired_value != desired_value &&
			(!TEST_FLAG(device_group->flags, _device_group_can_change_only_once_bit) || !TEST_FLAG(device_group->flags, _device_group_changed_once_bit)))
		{
			SET_FLAG(device_group->flags, _device_group_changed_once_bit, true);
			device_group->desired_value = desired_value;
			success = true;
		}
	}

	if (success)
	{
		c_object_iterator<device_datum> iterator;

		iterator.begin(_object_mask_device, 0);
		while (iterator.next())
		{
			device_datum const *device = iterator.get_datum();
			device_definition const *device_definition = device_definition_get(device->definition_index);

			if (device->device.power_group_index == group_index)
			{
				device_effect_new(iterator.get_index(), desired_value > 0.0f ? device_definition->device.repowered_effect.index : device_definition->device.depowered_effect.index);
			}
		}
	}

	return success;
}

void device_set_actual_position(long device_index, real desired_value)
{
	if (device_index != NONE)
	{
		device_datum const *device = device_get(device_index);

		if (device->device.position_group_index != NONE)
		{
			device_group_set_actual_value(device->device.position_group_index, desired_value);
		}
	}
}

void device_set_never_appears_locked(long device_index, bool never_appears_locked)
{
	if (device_index != NONE)
	{
		machine_datum *machine = machine_try_and_get(device_index);

		if (machine)
		{
			SET_FLAG(machine->machine.flags, _machine_never_appears_locked_bit, never_appears_locked);
		}
	}
}

void device_group_set_actual_value(short group_index, real value)
{
	c_object_iterator<device_datum> iterator;

	{
		device_group_datum *device_group;

		value = PIN(value, 0.0f, 1.0f);
		device_group = device_group_get(group_index);
		device_group->desired_value = value;
	}

	iterator.begin(_object_mask_device, 0);
	while (iterator.next())
	{
		device_datum *device = iterator.get_datum();

		if (device->device.power_group_index == group_index)
		{
			SET_FLAG(device->device.flags, _device_animation_changed_bit, true);
			device->device.power = value;
			device->device.power_velocity = 0.0f;
		}

		if (device->device.position_group_index == group_index)
		{
			SET_FLAG(device->device.flags, _device_animation_changed_bit, true);
			device->device.position = value;
			device->device.position_velocity = 0.0f;
		}
	}
}

void device_one_sided_set(long device_index, bool one_sided)
{
	machine_datum *machine = machine_try_and_get(device_index);

	if (machine)
	{
		SET_FLAG(machine->machine.flags, _machine_one_sided_bit, one_sided);
	}
}

void device_operates_automatically_set(long device_index, bool operates_automatically)
{
	machine_datum *machine = machine_try_and_get(device_index);

	if (machine)
	{
		SET_FLAG(machine->machine.flags, _machine_does_not_operate_automatically_bit, !operates_automatically);
	}
}

void device_group_change_only_once_more_set(long device_group_index, bool change_only_once)
{
	if (device_group_index != NONE)
	{
		device_group_datum *device_group = device_group_get(device_group_index);

		SET_FLAG(device_group->flags, _device_group_can_change_only_once_bit, change_only_once);
		SET_FLAG(device_group->flags, _device_group_changed_once_bit, false);
	}
}

real device_group_get_value(short group_index)
{
	device_group_datum const *device_group = device_group_get(group_index);

	return device_group->desired_value;
}

void device_add_scenario_information(long device_index, s_scenario_device_datum *scenario_device)
{
	device_datum *device = device_get(device_index);
	device_definition const *device_definition = device_definition_get(device->definition_index);
	device_group_datum const *power_group;
	device_group_datum const *position_group;

	device->device.power_group_index = scenario_device->power_group_index == NONE ?
		device_group_new(TEST_FLAG(scenario_device->flags, _scenario_device_initially_off_bit) ? 0.0f : 1.0f, FLAG(_device_group_runtime_bit)) :
		scenario_device->power_group_index;
	device->device.position_group_index = scenario_device->position_group_index == NONE ?
		device_group_new(TEST_FLAG(scenario_device->flags, _scenario_device_initially_open_bit) ? 1.0f : 0.0f,
			TEST_FLAG(scenario_device->flags, _scenario_device_changes_only_once_bit) ? FLAG(_device_group_runtime_bit)|FLAG(_device_group_can_change_only_once_bit) : FLAG(_device_group_runtime_bit)) :
		scenario_device->position_group_index;

	device->device.power = device_group_get(device->device.power_group_index)->desired_value;
	device->device.position = device_group_get(device->device.position_group_index)->desired_value;

	power_group = device_group_get(device->device.power_group_index);
	position_group = device_group_get(device->device.position_group_index);

	if (TEST_FLAG(scenario_device->flags, _scenario_device_position_reversed_bit))
	{
		SET_FLAG(device->device.flags, _device_position_reversed_bit, true);
	}

	if (TEST_FLAG(scenario_device->flags, _scenario_device_not_usable_bit))
	{
		SET_FLAG(device->device.flags, _device_not_usable_bit, true);
	}
}

void device_touched(long device_index, long unit_index)
{
	device_datum const *device = device_get(device_index);

	switch (device->object.type)
	{
	case _object_type_machine:
		machine_bumped(device_index, unit_index);
		break;
	case _object_type_control:
		control_touched(device_index, unit_index);
		break;
	}
}

bool device_can_change_position(long device_index)
{
	device_datum const *device = device_get(device_index);
	bool can_change_position = false;

	if (device->device.position_group_index != NONE)
	{
		device_group_datum const *position_group = device_group_get(device->device.position_group_index);
		device_group_datum const *power_group = device_group_get(device->device.power_group_index);

		can_change_position = true;

		if (TEST_FLAG(position_group->flags, _device_group_can_change_only_once_bit) &&
			TEST_FLAG(position_group->flags, _device_group_changed_once_bit))
		{
			can_change_position = false;
		}

		if (TEST_FLAG(device->device.flags, _device_not_usable_bit))
		{
			can_change_position = false;
		}

		if (power_group->desired_value != 1.0f)
		{
			can_change_position = false;
		}
	}

	return can_change_position;
}

bool device_frontfacing(long device_index, real_point3d const *point, real_vector3d const *vector)
{
	control_datum const *control = control_try_and_get(device_index);
	bool frontfacing = true;

	if (control)
	{
		object_marker marker;

		if (!TEST_FLAG(control->control.flags, _control_usable_from_both_sides_bit) &&
			object_get_marker_by_name(device_index, "front", &marker, 1) == 1 &&
			dot_product3d(&marker.matrix.forward, vector) > 0.0f)
		{
			frontfacing = false;
		}
	}

	return frontfacing;
}

void device_effect_new(long device_index, long effect_index)
{
	if (effect_index != NONE)
	{
		device_datum const *device = device_get(device_index);

		switch (tag_get_group_tag(effect_index))
		{
		case EFFECT_DEFINITION_TAG:
			effect_new_from_object(effect_index, device_index, device_index, device->device.position, device->device.power, NULL, NULL);
			break;
		case SOUND_DEFINITION_TAG:
			object_impulse_sound_new(device_index, effect_index, NONE, global_origin3d, global_forward3d, 1.0f);
			break;
		default:
			match_vassert(THIS_FILE, 804, false, NULL);
		}
	}
}

/* ---------- private code */

static short device_group_new(real desired_value, unsigned long flags)
{
	short group_index = (short)datum_new(device_groups_data);

	if (group_index != NONE)
	{
		device_group_datum *device_group = device_group_get(group_index);

		device_group->desired_value = desired_value;
		device_group->flags = flags;
	}
	else
	{
		match_vassert(THIS_FILE, 828, false, "no more free device groups");
	}

	return group_index;
}

static void device_group_delete(short device_group_index)
{
	if (device_group_index != NONE)
	{
		device_group_datum const *device_group = device_group_get(device_group_index);

		if (TEST_FLAG(device_group->flags, _device_group_runtime_bit))
		{
			datum_delete(device_groups_data, device_group_index);
		}
	}
}

static void create_initial_device_groups(void)
{
	scenario *scenario = global_scenario_get();
	short group_index;

	for (group_index = 0; group_index < scenario->device_groups.count; group_index++)
	{
		scenario_device_group const *device_group = TAG_BLOCK_GET_ELEMENT(&scenario->device_groups, group_index, scenario_device_group);
		unsigned long flags = 0;
		short new_group_index;

		if (TEST_FLAG(device_group->flags, _scenario_device_group_can_change_only_once_bit))
		{
			SET_FLAG(flags, _device_group_can_change_only_once_bit, true);
		}

		new_group_index = device_group_new(device_group->initial_value, flags);
		match_assert(THIS_FILE, 868, new_group_index==group_index);
	}
}
