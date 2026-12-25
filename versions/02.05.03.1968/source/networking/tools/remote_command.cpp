/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/tools/remote_command.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------- public code */

bool remote_scenario_update(
	void)
{
	return false;
}

void remote_camera_force_update(
	void)
{
}

bool remote_add_object(
	long object_type,
	long new_object_count)
{
	return false;
}

bool remote_modify_object(
	long object_type,
	long current_object_count,
	long scenario_datum_index,
	bool force_transmission)
{
	return false;
}

bool remote_delete_object(
	long object_type,
	long pre_deletion_object_count,
	long deleted_scenario_datum_index)
{
	return false;
}

bool remote_add_light(
	long original_light_count)
{
	return false;
}

bool remote_modify_light(
	long current_light_count,
	long scenario_light_index,
	bool force_transmission)
{
	return false;
}

bool remote_delete_light(
	long original_light_count,
	long scenario_light_index)
{
	return false;
}

bool remote_sound_command(
	long sound_command,
	void *command_data,
	long command_length)
{
	return false;
}

bool remote_hs_expression_send(
	char const *expression)
{
	return false;
}

bool remote_tag_placement(
	unsigned long group_tag,
	char const *tag_path)
{
	return false;
}
