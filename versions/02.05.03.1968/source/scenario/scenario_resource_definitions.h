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

enum scenario_ai_resource_type
{
	_scenario_ai_resource0 = 0,
	_scenario_ai_resource1,
	k_number_of_scenario_ai_types
};

/* ---------- types */

/* The tags that a scenario is split into, so that several people can edit it. */
struct scenario_resources_definition
{
	tag_block references;                         /* tag_reference, by scenario_resource_type */
	tag_block script_sources;                     /* tag_reference 'hsc*' */
	tag_block ai_resources;                       /* tag_reference 'ai**', by scenario_ai_resource_type */
};

/* ---------- prototypes */

void scenario_resources_initialize(void);
char const *scenario_get_scenario_resource_name(scenario_resource_type type);
bool scenario_has_split_scenario_resources(long scenario_index);
bool scenario_has_split_hs_source(long scenario_index);
bool scenario_has_split_ai_resources(long scenario_index);
bool scenario_load_scenario_resources_for_editing(long scenario_index);
bool scenario_merge_scenario_resources(long scenario_index);
bool scenario_merge_hs_source(long scenario_index);
bool scenario_merge_ai_resources(long scenario_index, bool for_editing);
bool scenario_active_ai_resource_editable(long scenario_index);
bool scenario_set_active_ai_resource(long scenario_index, scenario_ai_resource_type type);
bool scenario_resource_can_edit_block_definition(long scenario_index, tag_block_definition const *definition, bool *block_in_resource);
void scenario_resource_save_begin(scenario_resources_definition *resources);
bool scenario_resource_save(long scenario_index, char const *name, scenario_resources_definition *resources, scenario_resource_type type, bool check_read_only);
bool scenario_resource_save_end(scenario_resources_definition *resources, bool cancelled, bool save);
bool scenario_resource_load(long scenario_index, scenario_resources_definition const *resources, scenario_resource_type type);

/* ---------- globals */

extern long default_scenario_ai_type;
extern tag_block_definition scenario_resources_block;

#endif // __SCENARIO_RESOURCE_DEFINITIONS_H__
