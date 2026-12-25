#ifndef __SCENARIO_RESOURCE_DEFINITIONS_H__
#define __SCENARIO_RESOURCE_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "tag_files/tag_groups.h"

/* ---------- constants */

enum scenario_resource_type
{
	_scenario_resource_scenery = 0,
	_scenario_resource_bipeds,
	_scenario_resource_vehicles,
	_scenario_resource_equipment,
	_scenario_resource_weapons,
	_scenario_resource_sound_scenery,
	_scenario_resource_lights,
	_scenario_resource_devices,
	_scenario_resource_decals,
	_scenario_resource_cinematics,
	_scenario_resource_trigger_volumes,
	_scenario_resource_cluster_data,
	NUMBER_OF_SCENARIO_RESOURCE_TYPES
};

/* ---------- types */

/* The tags that a scenario is split into, so that several people can edit it. */
struct scenario_resources_definition
{
	tag_block references;
	tag_block script_sources;
	tag_block ai_resources;
};

/* ---------- prototypes */

bool scenario_has_split_scenario_resources(long scenario_index);
bool scenario_load_scenario_resources_for_editing(long scenario_index);
bool scenario_merge_scenario_resources(long scenario_index);
bool scenario_resource_can_edit_block_definition(long scenario_index, tag_block_definition const *definition, bool *is_resource);
char const *scenario_get_scenario_resource_name(scenario_resource_type type);
void scenario_resource_save_begin(scenario_resources_definition *resources);
bool scenario_resource_save(long scenario_index, char const *name, scenario_resources_definition *resources, scenario_resource_type type, bool silent);
bool scenario_resource_save_end(scenario_resources_definition *resources, bool cancelled, bool silent);

/* ---------- globals */

extern long default_scenario_ai_type;

#endif // __SCENARIO_RESOURCE_DEFINITIONS_H__
