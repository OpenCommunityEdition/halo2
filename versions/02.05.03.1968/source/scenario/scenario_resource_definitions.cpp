/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai_orders.h"
#include "ai/ai_scenario_definitions.h"
#include "ai/cs_scenario_definitions.h"
#include "ai/squads.h"
#include "ai/styles.h"
#include "ai/zone.h"
#include "cseries/cseries_errors.h"
#include "cseries/runtime_platform.h"
#include "cseries/sort.h"
#include "cutscene/recorded_animation_definitions.h"
#include "hs/hs.h"
#include "hs/hs_scenario_definitions.h"
#include "main/console.h"
#include "math/real_math.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "scenario/scenario_object_definitions.h"
#include "scenario/scenario_resource_definitions.h"
#include "structures/structure_bsp_definitions.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_groups.h"
#include "toolbox/tag_helpers.h"

#include <malloc.h>
#include <stddef.h>

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\scenario\\scenario_resource_definitions.cpp"

#define HS_SOURCE_FILE_TAG 'hsc*'
#define SCENARIO_AI_RESOURCE_TAG 'ai**'

/* The fields of a resource are sorted by their type. */
enum scenario_resource_field_type
{
	_scenario_resource_field_replace_block = 0,
	_scenario_resource_field_replace_data,
	_scenario_resource_field_append_block,
	_scenario_resource_field_master_block,        /* stays in the scenario, the resource only has a copy */
	_scenario_resource_field_terminator,
	NUMBER_OF_SCENARIO_RESOURCE_FIELD_TYPES
};

enum split_ai_action
{
	_split_ai_action_load = 0,
	_split_ai_action_save,
	_split_ai_action_adjust_indexes,
	_split_ai_action_append,
	NUMBER_OF_SPLIT_AI_ACTIONS
};

/* ---------- types */

struct scenario_resource_field_definition
{
	scenario_resource_field_type type;
	void const *definition;                       /* tag_block_definition or tag_data_definition */
	long scenario_offset;
	long resource_offset;
	long order;
};

struct scenario_resource_private_definition
{
	scenario_resource_type type;
	unsigned long group_tag;
	scenario_resource_field_definition fields[];
};

/* scenery, bipeds, vehicles, equipment, weapons, sound scenery and lights */
struct scenario_objects_resource
{
	tag_block object_names;
	tag_block environment_objects;
	tag_block structure_bsp_references;
	tag_block palette;
	tag_block objects;
};

struct scenario_devices_resource
{
	tag_block object_names;
	tag_block environment_objects;
	tag_block structure_bsp_references;
	tag_block device_groups;
	tag_block machines;
	tag_block machine_palette;
	tag_block controls;
	tag_block control_palette;
	tag_block light_fixtures;
	tag_block light_fixture_palette;
};

struct scenario_decals_resource
{
	tag_block palette;
	tag_block decals;
};

struct scenario_cinematics_resource
{
	tag_block flags;
	tag_block camera_points;
	tag_block recorded_animations;
};

struct scenario_trigger_volumes_resource
{
	tag_block trigger_volumes;
};

struct scenario_cluster_data_resource
{
	tag_block cluster_data;
	tag_block background_sound_palette;
	tag_block sound_environment_palette;
};

struct scenario_ai_resource
{
	tag_block style_palette;
	tag_block squad_groups;
	tag_block squads;
	tag_block zones;
	tag_block character_palette;
	tag_block animation_references;
	tag_block script_references;
	tag_block recording_references;
	tag_block conversations;
	tag_block scripting_data;
	tag_block orders;
	tag_block triggers;
};

/* ---------- prototypes */

bool sort_resource_field(scenario_resource_field_definition const *field0, scenario_resource_field_definition const *field1, void const *data);

static long scenario_resource_type_from_block_definition(tag_block_definition const *definition);
static long get_loadable_tag_index(long tag_index);
static long find_or_create_resource_tag(unsigned long group_tag, char const *name);
static bool scenario_resource_type_can_edit(long scenario_index, long type);
static bool block_definition_has_block_definition_recursive(tag_block_definition const *block_definition, tag_block_definition const *definition);
static bool tag_block_match_element_recursive(tag_field const *fields, void *element0, void *element1);
static long tag_block_find_element(tag_block *block, tag_block *source_block, long source_index);
static bool scenario_update_split_ai_recursive(long scenario_index, long ai_resource_index, tag_block *scenario_block, tag_block *resource_block, split_ai_action action);
static bool scenario_update_split_ai(long scenario_index, long ai_resource_index, split_ai_action action);
static bool scenario_handle_split_ai_action(long scenario_index, long ai_resource_index, tag_block *scenario_block, tag_block *resource_block, split_ai_action action);

/* ---------- globals */

extern tag_block_definition ai_animation_reference_block;
extern tag_block_definition ai_conversation_block;
extern tag_block_definition ai_recording_reference_block;
extern tag_block_definition ai_script_reference_block;
extern tag_block_definition character_palette_block;
extern tag_block_definition cs_script_data_block;
extern tag_block_definition orders_block;
extern tag_block_definition recorded_animation_block;
extern tag_block_definition squad_groups_block;
extern tag_block_definition structure_bsp_background_sound_palette_block;
extern tag_block_definition structure_bsp_sound_environment_palette_block;
extern tag_block_definition style_palette_block;
extern tag_block_definition triggers_block;
extern tag_block_definition zone_block;

long default_scenario_ai_type = _scenario_ai_resource0;

/* the first field of each resource that is not merged into the scenario */
scenario_resource_field_definition const *master_block_start[NUMBER_OF_SCENARIO_RESOURCE_TYPES];

static char const *scenario_resource_names[] =
{
	"scenery",
	"bipeds",
	"vehicles",
	"equipment",
	"weapons",
	"sound_scenery",
	"lights",
	"devices",
	"decals",
	"cinematics",
	"trigger_volumes",
	"cluster data",
	"master",
	"cinematic"
};

scenario_resource_private_definition scenery_resource_private_definition =
{
	_scenario_resource_scenery,
	'*cen',
	{
		{ _scenario_resource_field_append_block, &scenario_object_names_block, offsetof(scenario, object_names), offsetof(scenario_objects_resource, object_names) },
		{ _scenario_resource_field_append_block, &scenario_environment_object_block, offsetof(scenario, environment_objects), offsetof(scenario_objects_resource, environment_objects) },
		{ _scenario_resource_field_master_block, &scenario_structure_bsp_reference_block, offsetof(scenario, structure_bsp_references), offsetof(scenario_objects_resource, structure_bsp_references) },
		{ _scenario_resource_field_replace_block, &scenario_scenery_block, offsetof(scenario, scenery), offsetof(scenario_objects_resource, objects) },
		{ _scenario_resource_field_replace_block, &scenario_scenery_palette_block, offsetof(scenario, scenery_palette), offsetof(scenario_objects_resource, palette) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_scenery_resource, '*cen', 1, sizeof(scenario_objects_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "names", &scenario_object_names_block },
	{ _field_block, "environment objects", &scenario_environment_object_block },
	{ _field_block, "structure references", &scenario_structure_bsp_reference_block },
	{ _field_block, "palette", &scenario_scenery_palette_block },
	{ _field_block, "objects", &scenario_scenery_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition biped_resource_private_definition =
{
	_scenario_resource_bipeds,
	'*ipd',
	{
		{ _scenario_resource_field_append_block, &scenario_object_names_block, offsetof(scenario, object_names), offsetof(scenario_objects_resource, object_names) },
		{ _scenario_resource_field_append_block, &scenario_environment_object_block, offsetof(scenario, environment_objects), offsetof(scenario_objects_resource, environment_objects) },
		{ _scenario_resource_field_master_block, &scenario_structure_bsp_reference_block, offsetof(scenario, structure_bsp_references), offsetof(scenario_objects_resource, structure_bsp_references) },
		{ _scenario_resource_field_replace_block, &scenario_biped_block, offsetof(scenario, bipeds), offsetof(scenario_objects_resource, objects) },
		{ _scenario_resource_field_replace_block, &scenario_biped_palette_block, offsetof(scenario, biped_palette), offsetof(scenario_objects_resource, palette) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_bipeds_resource, '*ipd', 1, sizeof(scenario_objects_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "names", &scenario_object_names_block },
	{ _field_block, "environment objects", &scenario_environment_object_block },
	{ _field_block, "structure references", &scenario_structure_bsp_reference_block },
	{ _field_block, "palette", &scenario_biped_palette_block },
	{ _field_block, "objects", &scenario_biped_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition vehicle_resource_private_definition =
{
	_scenario_resource_vehicles,
	'*ehi',
	{
		{ _scenario_resource_field_append_block, &scenario_object_names_block, offsetof(scenario, object_names), offsetof(scenario_objects_resource, object_names) },
		{ _scenario_resource_field_append_block, &scenario_environment_object_block, offsetof(scenario, environment_objects), offsetof(scenario_objects_resource, environment_objects) },
		{ _scenario_resource_field_master_block, &scenario_structure_bsp_reference_block, offsetof(scenario, structure_bsp_references), offsetof(scenario_objects_resource, structure_bsp_references) },
		{ _scenario_resource_field_replace_block, &scenario_vehicle_block, offsetof(scenario, vehicles), offsetof(scenario_objects_resource, objects) },
		{ _scenario_resource_field_replace_block, &scenario_vehicle_palette_block, offsetof(scenario, vehicle_palette), offsetof(scenario_objects_resource, palette) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_vehicles_resource, '*ehi', 1, sizeof(scenario_objects_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "names", &scenario_object_names_block },
	{ _field_block, "environment objects", &scenario_environment_object_block },
	{ _field_block, "structure references", &scenario_structure_bsp_reference_block },
	{ _field_block, "palette", &scenario_vehicle_palette_block },
	{ _field_block, "objects", &scenario_vehicle_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition equipment_resource_private_definition =
{
	_scenario_resource_equipment,
	'*qip',
	{
		{ _scenario_resource_field_append_block, &scenario_object_names_block, offsetof(scenario, object_names), offsetof(scenario_objects_resource, object_names) },
		{ _scenario_resource_field_append_block, &scenario_environment_object_block, offsetof(scenario, environment_objects), offsetof(scenario_objects_resource, environment_objects) },
		{ _scenario_resource_field_master_block, &scenario_structure_bsp_reference_block, offsetof(scenario, structure_bsp_references), offsetof(scenario_objects_resource, structure_bsp_references) },
		{ _scenario_resource_field_replace_block, &scenario_equipment_block, offsetof(scenario, equipment), offsetof(scenario_objects_resource, objects) },
		{ _scenario_resource_field_replace_block, &scenario_equipment_palette_block, offsetof(scenario, equipment_palette), offsetof(scenario_objects_resource, palette) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_equipment_resource, '*qip', 1, sizeof(scenario_objects_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "names", &scenario_object_names_block },
	{ _field_block, "environment objects", &scenario_environment_object_block },
	{ _field_block, "structure references", &scenario_structure_bsp_reference_block },
	{ _field_block, "palette", &scenario_equipment_palette_block },
	{ _field_block, "objects", &scenario_equipment_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition weapon_resource_private_definition =
{
	_scenario_resource_weapons,
	'*eap',
	{
		{ _scenario_resource_field_append_block, &scenario_object_names_block, offsetof(scenario, object_names), offsetof(scenario_objects_resource, object_names) },
		{ _scenario_resource_field_append_block, &scenario_environment_object_block, offsetof(scenario, environment_objects), offsetof(scenario_objects_resource, environment_objects) },
		{ _scenario_resource_field_master_block, &scenario_structure_bsp_reference_block, offsetof(scenario, structure_bsp_references), offsetof(scenario_objects_resource, structure_bsp_references) },
		{ _scenario_resource_field_replace_block, &scenario_weapon_block, offsetof(scenario, weapons), offsetof(scenario_objects_resource, objects) },
		{ _scenario_resource_field_replace_block, &scenario_weapon_palette_block, offsetof(scenario, weapon_palette), offsetof(scenario_objects_resource, palette) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_weapons_resource, '*eap', 1, sizeof(scenario_objects_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "names", &scenario_object_names_block },
	{ _field_block, "environment objects", &scenario_environment_object_block },
	{ _field_block, "structure references", &scenario_structure_bsp_reference_block },
	{ _field_block, "palette", &scenario_weapon_palette_block },
	{ _field_block, "objects", &scenario_weapon_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition sound_scenery_resource_private_definition =
{
	_scenario_resource_sound_scenery,
	'*sce',
	{
		{ _scenario_resource_field_append_block, &scenario_object_names_block, offsetof(scenario, object_names), offsetof(scenario_objects_resource, object_names) },
		{ _scenario_resource_field_append_block, &scenario_environment_object_block, offsetof(scenario, environment_objects), offsetof(scenario_objects_resource, environment_objects) },
		{ _scenario_resource_field_master_block, &scenario_structure_bsp_reference_block, offsetof(scenario, structure_bsp_references), offsetof(scenario_objects_resource, structure_bsp_references) },
		{ _scenario_resource_field_replace_block, &scenario_sound_scenery_block, offsetof(scenario, sound_scenery), offsetof(scenario_objects_resource, objects) },
		{ _scenario_resource_field_replace_block, &scenario_sound_scenery_palette_block, offsetof(scenario, sound_scenery_palette), offsetof(scenario_objects_resource, palette) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_sound_scenery_resource, '*sce', 1, sizeof(scenario_objects_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "names", &scenario_object_names_block },
	{ _field_block, "environment objects", &scenario_environment_object_block },
	{ _field_block, "structure references", &scenario_structure_bsp_reference_block },
	{ _field_block, "palette", &scenario_sound_scenery_palette_block },
	{ _field_block, "objects", &scenario_sound_scenery_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition lights_resource_private_definition =
{
	_scenario_resource_lights,
	'*igh',
	{
		{ _scenario_resource_field_append_block, &scenario_object_names_block, offsetof(scenario, object_names), offsetof(scenario_objects_resource, object_names) },
		{ _scenario_resource_field_append_block, &scenario_environment_object_block, offsetof(scenario, environment_objects), offsetof(scenario_objects_resource, environment_objects) },
		{ _scenario_resource_field_master_block, &scenario_structure_bsp_reference_block, offsetof(scenario, structure_bsp_references), offsetof(scenario_objects_resource, structure_bsp_references) },
		{ _scenario_resource_field_replace_block, &scenario_light_block, offsetof(scenario, lights), offsetof(scenario_objects_resource, objects) },
		{ _scenario_resource_field_replace_block, &scenario_light_palette_block, offsetof(scenario, lights_palette), offsetof(scenario_objects_resource, palette) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_lights_resource, '*igh', 1, sizeof(scenario_objects_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "names", &scenario_object_names_block },
	{ _field_block, "environment objects", &scenario_environment_object_block },
	{ _field_block, "structure references", &scenario_structure_bsp_reference_block },
	{ _field_block, "palette", &scenario_light_palette_block },
	{ _field_block, "objects", &scenario_light_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition devices_resource_private_definition =
{
	_scenario_resource_devices,
	'dgr*',
	{
		{ _scenario_resource_field_append_block, &scenario_object_names_block, offsetof(scenario, object_names), offsetof(scenario_devices_resource, object_names) },
		{ _scenario_resource_field_append_block, &scenario_environment_object_block, offsetof(scenario, environment_objects), offsetof(scenario_devices_resource, environment_objects) },
		{ _scenario_resource_field_master_block, &scenario_structure_bsp_reference_block, offsetof(scenario, structure_bsp_references), offsetof(scenario_devices_resource, structure_bsp_references) },
		{ _scenario_resource_field_replace_block, &scenario_machine_block, offsetof(scenario, machines), offsetof(scenario_devices_resource, machines) },
		{ _scenario_resource_field_replace_block, &scenario_machine_palette_block, offsetof(scenario, machine_palette), offsetof(scenario_devices_resource, machine_palette) },
		{ _scenario_resource_field_replace_block, &scenario_control_block, offsetof(scenario, controls), offsetof(scenario_devices_resource, controls) },
		{ _scenario_resource_field_replace_block, &scenario_control_palette_block, offsetof(scenario, control_palette), offsetof(scenario_devices_resource, control_palette) },
		{ _scenario_resource_field_replace_block, &scenario_light_fixture_block, offsetof(scenario, light_fixtures), offsetof(scenario_devices_resource, light_fixtures) },
		{ _scenario_resource_field_replace_block, &scenario_light_fixture_palette_block, offsetof(scenario, light_fixture_palette), offsetof(scenario_devices_resource, light_fixture_palette) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_devices_resource, 'dgr*', 1, sizeof(scenario_devices_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "names", &scenario_object_names_block },
	{ _field_block, "environment objects", &scenario_environment_object_block },
	{ _field_block, "structure references", &scenario_structure_bsp_reference_block },
	{ _field_block, "device groups", &device_group_block },
	{ _field_block, "machines", &scenario_machine_block },
	{ _field_block, "machine palette", &scenario_machine_palette_block },
	{ _field_block, "controls", &scenario_control_block },
	{ _field_block, "control palette", &scenario_control_palette_block },
	{ _field_block, "light fixtures", &scenario_light_fixture_block },
	{ _field_block, "light fixture palette", &scenario_light_fixture_palette_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition decal_resource_private_definition =
{
	_scenario_resource_decals,
	'dec*',
	{
		{ _scenario_resource_field_replace_block, &scenario_decal_palette_block, offsetof(scenario, decal_palette), offsetof(scenario_decals_resource, palette) },
		{ _scenario_resource_field_replace_block, &scenario_decals_block, offsetof(scenario, decals), offsetof(scenario_decals_resource, decals) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_decals_resource, 'dec*', 1, sizeof(scenario_decals_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "palette", &scenario_decal_palette_block },
	{ _field_block, "decals", &scenario_decals_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition cinematic_resource_private_definition =
{
	_scenario_resource_cinematics,
	'cin*',
	{
		{ _scenario_resource_field_replace_block, &scenario_cutscene_flag_block, offsetof(scenario, cutscene_flags), offsetof(scenario_cinematics_resource, flags) },
		{ _scenario_resource_field_replace_block, &scenario_cutscene_camera_point_block, offsetof(scenario, cutscene_camera_points), offsetof(scenario_cinematics_resource, camera_points) },
		{ _scenario_resource_field_replace_block, &recorded_animation_block, offsetof(scenario, recorded_animations), offsetof(scenario_cinematics_resource, recorded_animations) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_cinematics_resource, 'cin*', 1, sizeof(scenario_cinematics_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "flags", &scenario_cutscene_flag_block },
	{ _field_block, "camera points", &scenario_cutscene_camera_point_block },
	{ _field_block, "recorded animations", &recorded_animation_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition trigger_volume_resource_private_definition =
{
	_scenario_resource_trigger_volumes,
	'trg*',
	{
		{ _scenario_resource_field_replace_block, &scenario_trigger_volume_block, offsetof(scenario, trigger_volumes), offsetof(scenario_trigger_volumes_resource, trigger_volumes) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_trigger_volumes_resource, 'trg*', 1, sizeof(scenario_trigger_volumes_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "trigger volumes", &scenario_trigger_volume_block },
	FIELD_TERMINATOR
};

scenario_resource_private_definition cluster_data_resource_private_definition =
{
	_scenario_resource_cluster_data,
	'clu*',
	{
		{ _scenario_resource_field_replace_block, &scenario_cluster_data_block, offsetof(scenario, cluster_data), offsetof(scenario_cluster_data_resource, cluster_data) },
		{ _scenario_resource_field_replace_block, &structure_bsp_background_sound_palette_block, offsetof(scenario, background_sound_palette), offsetof(scenario_cluster_data_resource, background_sound_palette) },
		{ _scenario_resource_field_replace_block, &structure_bsp_sound_environment_palette_block, offsetof(scenario, sound_environment_palette), offsetof(scenario_cluster_data_resource, sound_environment_palette) },
		{ _scenario_resource_field_terminator }
	}
};

TAG_GROUP(scenario_cluster_data_resource, 'clu*', 1, sizeof(scenario_cluster_data_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "cluster data", &scenario_cluster_data_block },
	{ _field_block, "background sound palette", &structure_bsp_background_sound_palette_block },
	{ _field_block, "sound environment palette", &structure_bsp_sound_environment_palette_block },
	FIELD_TERMINATOR
};

TAG_GROUP_WITH_BLOCK(scenario_hs_source_file, HS_SOURCE_FILE_TAG, 1, FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL, hs_source_files_block);

TAG_GROUP(scenario_ai_resource, SCENARIO_AI_RESOURCE_TAG, 1, sizeof(scenario_ai_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit), NONE, NULL)
{
	{ _field_block, "style pallette", &style_palette_block },
	{ _field_block, "squad groups", &squad_groups_block },
	{ _field_block, "squads", &squads_block },
	{ _field_block, "zones", &zone_block },
	{ _field_block, "character palette", &character_palette_block },
	{ _field_block, "ai animation references", &ai_animation_reference_block },
	{ _field_block, "ai script references", &ai_script_reference_block },
	{ _field_block, "ai recording references", &ai_recording_reference_block },
	{ _field_block, "ai conversations", &ai_conversation_block },
	{ _field_block, "scripting data", &cs_script_data_block },
	{ _field_block, "Orders", &orders_block },
	{ _field_block, "Triggers", &triggers_block },
	FIELD_TERMINATOR
};

/* blocks of one element, whose own blocks are appended */
static tag_block_definition const *split_ai_recursive_blocks[] =
{
	&cs_script_data_block
};

static TAG_REFERENCE_DEFINITION(scenario_resource_reference, NONE);

static TAG_REFERENCE_DEFINITION(scenario_hs_source_reference, HS_SOURCE_FILE_TAG);

tag_reference_definition scenario_ai_resource_reference_definition = { FLAG(_tag_reference_non_resolving_bit), SCENARIO_AI_RESOURCE_TAG, NULL };

TAG_BLOCK(scenario_resource_reference_block, NUMBER_OF_SCENARIO_RESOURCE_TYPES, sizeof(tag_reference), NULL, NULL, NULL)
{
	{ _field_tag_reference, "reference*", &scenario_resource_reference },
	FIELD_TERMINATOR
};

TAG_BLOCK(scenario_hs_source_reference_block, k_maximum_hs_source_files_per_scenario, sizeof(tag_reference), NULL, NULL, NULL)
{
	{ _field_tag_reference, "reference*", &scenario_hs_source_reference },
	FIELD_TERMINATOR
};

TAG_BLOCK(scenario_ai_resource_reference_block, k_number_of_scenario_ai_types, sizeof(tag_reference), NULL, NULL, NULL)
{
	{ _field_tag_reference, "reference*", &scenario_ai_resource_reference_definition },
	FIELD_TERMINATOR
};

GLOBAL_TAG_BLOCK(scenario_resources_block, 1, sizeof(scenario_resources_definition), NULL, NULL, NULL)
{
	{ _field_block, "references*", &scenario_resource_reference_block },
	{ _field_block, "script source*", &scenario_hs_source_reference_block },
	{ _field_block, "ai resources*", &scenario_ai_resource_reference_block },
	FIELD_TERMINATOR
};

/* in the order of scenario_resource_type */
static scenario_resource_private_definition *scenario_resource_private_definitions[] =
{
	&scenery_resource_private_definition,
	&biped_resource_private_definition,
	&vehicle_resource_private_definition,
	&equipment_resource_private_definition,
	&weapon_resource_private_definition,
	&sound_scenery_resource_private_definition,
	&lights_resource_private_definition,
	&devices_resource_private_definition,
	&decal_resource_private_definition,
	&cinematic_resource_private_definition,
	&trigger_volume_resource_private_definition,
	&cluster_data_resource_private_definition
};

/* ---------- code */

static inline scenario_resource_private_definition *scenario_resource_private_definition_get(long type)
{
	return IN_RANGE(type, 0, NUMBER_OF_SCENARIO_RESOURCE_TYPES - 1) ? scenario_resource_private_definitions[type] : NULL;
}

bool sort_resource_field(scenario_resource_field_definition const *field0, scenario_resource_field_definition const *field1, void const *data)
{
	return field0->type == field1->type ? field0->order > field1->order : field0->type > field1->type;
}

static long scenario_resource_type_from_block_definition(tag_block_definition const *definition)
{
	bool found = false;
	long type;

	for (type = 0; type < NUMBER_OF_SCENARIO_RESOURCE_TYPES; type++)
	{
		scenario_resource_field_definition const *resource_field;

		for (resource_field = scenario_resource_private_definition_get(type)->fields; resource_field->type != _scenario_resource_field_terminator; resource_field++)
		{
			if (resource_field->type == _scenario_resource_field_replace_block && resource_field->definition == definition)
			{
				found = true;
				break;
			}
		}

		if (found)
		{
			break;
		}
	}

	return type == NUMBER_OF_SCENARIO_RESOURCE_TYPES ? NONE : type;
}

static long get_loadable_tag_index(long tag_index)
{
	long loadable_tag_index = tag_index;

	if (get_runtime_platform_type() != _runtime_platform_xbox)
	{
		loadable_tag_index = tag_copy(tag_index);
	}

	match_assert(THIS_FILE, 1150, loadable_tag_index!=NONE);

	return loadable_tag_index;
}

static long find_or_create_resource_tag(unsigned long group_tag, char const *name)
{
	long tag_index = tag_loaded_exact(group_tag, name);

	if (tag_index == NONE)
	{
		tag_index = tag_new(group_tag, name);

		match_assert(THIS_FILE, 1167, tag_index!=NONE);
	}

	return tag_index;
}

static bool scenario_resource_type_can_edit(long scenario_index, long type)
{
	bool can_edit = true;
	scenario *scenario = scenario_get(scenario_index);

	if (scenario->scenario_resources.count)
	{
		scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);

		if (IN_RANGE(type, 0, resources->references.count - 1))
		{
			tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->references, type, tag_reference);

			can_edit = !tag_file_read_only(reference->group_tag, reference->name);
		}
	}

	return can_edit;
}

static bool block_definition_has_block_definition_recursive(tag_block_definition const *block_definition, tag_block_definition const *definition)
{
	bool found = false;
	c_tag_field_scanner scanner(block_definition->current_field_set->field_ptr, NULL);

	scanner.add_scan_type(_field_block);

	while (scanner.next())
	{
		tag_block_definition const *child_definition = (tag_block_definition const *)scanner.definition();

		if (child_definition == definition || block_definition_has_block_definition_recursive(child_definition, definition))
		{
			found = true;
			break;
		}
	}

	return found;
}

bool scenario_resource_can_edit_block_definition(long scenario_index, tag_block_definition const *definition, bool *block_in_resource)
{
	long type = scenario_resource_type_from_block_definition(definition);
	bool can_edit = true;

	match_assert(THIS_FILE, 1244, block_in_resource);

	*block_in_resource = false;

	if (type != NONE)
	{
		*block_in_resource = true;
		can_edit = scenario_resource_type_can_edit(scenario_index, type);
	}
	else if (scenario_has_split_ai_resources(scenario_index))
	{
		tag_group *group = tag_group_get(SCENARIO_AI_RESOURCE_TAG);

		if (block_definition_has_block_definition_recursive(group->header_block_definition, definition))
		{
			can_edit = scenario_active_ai_resource_editable(scenario_index);
			*block_in_resource = true;
		}
	}

	return can_edit;
}

void scenario_resources_initialize(void)
{
	long type;

	for (type = 0; type < NUMBER_OF_SCENARIO_RESOURCE_TYPES; type++)
	{
		scenario_resource_private_definition *definition = scenario_resource_private_definition_get(type);
		scenario_resource_field_definition *fields = definition->fields;
		long field_index;

		for (field_index = 0; fields[field_index].type != _scenario_resource_field_terminator; field_index++)
		{
		}

		qsort_elements(fields, field_index, sizeof(scenario_resource_field_definition), (sort_elements_compare_function)sort_resource_field, NULL);

		for (field_index = 0; fields[field_index].type < _scenario_resource_field_master_block; field_index++)
		{
		}

		master_block_start[type] = &definition->fields[field_index];
	}
}

void scenario_resource_save_begin(scenario_resources_definition *resources)
{
	long type;

	tag_block_resize(&resources->references, NUMBER_OF_SCENARIO_RESOURCE_TYPES);

	for (type = 0; type < NUMBER_OF_SCENARIO_RESOURCE_TYPES; type++)
	{
		tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->references, type, tag_reference);

		reference->index = NONE;
	}
}

bool scenario_resource_save(long scenario_index, char const *name, scenario_resources_definition *resources, scenario_resource_type type, bool check_read_only)
{
	bool success = false;
	scenario_resource_private_definition *definition;
	tag_reference *reference;
	char resource_name[TAG_FILE_NAME_LENGTH + 1];

	match_assert(THIS_FILE, 1453, IN_RANGE(type, 0, NUMBER_OF_SCENARIO_RESOURCE_TYPES-1));

	definition = scenario_resource_private_definition_get(type);
	reference = TAG_BLOCK_GET_ELEMENT(&resources->references, type, tag_reference);

	if (!name)
	{
		name = resource_name;
		csstrnzcpy(resource_name, reference->name, sizeof(resource_name));
	}

	if (check_read_only && tag_file_read_only(reference->group_tag, name))
	{
		error(_error_silent, "could not save changes made to '%s.%s'", name, tag_group_get(definition->group_tag)->name);
	}
	else
	{
		long resource_index = find_or_create_resource_tag(definition->group_tag, name);
		scenario *scenario = scenario_get(scenario_index);
		void *resource = tag_get(definition->group_tag, resource_index);
		scenario_resource_field_definition const *fields = definition->fields;
		long previous_resource_type_check = 0;
		long field_index;

		for (field_index = 0; fields[field_index].type != _scenario_resource_field_terminator; field_index++)
		{
			scenario_resource_field_definition const *resource_field = &fields[field_index];
			void *source;
			void *dest;

			match_assert(THIS_FILE, 1480, resource_field->type>=previous_resource_type_check);
			previous_resource_type_check = resource_field->type;

			source = (byte *)scenario + resource_field->scenario_offset;
			dest = (byte *)resource + resource_field->resource_offset;

			switch (resource_field->type)
			{
				case _scenario_resource_field_replace_block:
				{
					tag_block *source_block = (tag_block *)source;
					tag_block *dest_block = (tag_block *)dest;

					match_assert(THIS_FILE, 1492, source_block->definition==resource_field->definition);
					match_assert(THIS_FILE, 1495, dest_block->definition==resource_field->definition);

					tag_block_delete_all_elements(dest_block);
					duplicate_recursive_tag_block_elements(source_block, dest_block);
					break;
				}
				case _scenario_resource_field_replace_data:
				{
					tag_data *source_data = (tag_data *)source;
					tag_data *dest_data = (tag_data *)dest;
					tag_field field;

					match_assert(THIS_FILE, 1506, source_data->definition==resource_field->definition);
					match_assert(THIS_FILE, 1509, dest_data->definition==resource_field->definition);

					field.name = "";
					field.type = _field_data;
					field.definition = source_data->definition;
					tag_field_copy(&field, dest_data, source_data);
					break;
				}
				case _scenario_resource_field_append_block:
				case _scenario_resource_field_master_block:
				{
					tag_block *source_block = (tag_block *)source;
					tag_block *dest_block = (tag_block *)dest;

					match_assert(THIS_FILE, 1525, source_block->definition==resource_field->definition);
					match_assert(THIS_FILE, 1528, dest_block->definition==resource_field->definition);

					tag_block_delete_all_elements(dest_block);

					/* only copy the elements that the resource uses */
					{
						array_template<long> used_elements;
						long element_index;

						used_elements.resize(BIT_VECTOR_SIZE_IN_LONGS(source_block->count));
						used_elements.bit_vector_clear();

						{
							recursive_field_iterator iterator(resource_index);

							iterator.add_scan_type(_field_short_block_index);
							iterator.add_scan_type(_field_custom_short_block_index);
							iterator.add_scan_type(_field_long_block_index);
							iterator.add_scan_type(_field_custom_long_block_index);

							while (iterator.next())
							{
								tag_field const *field = iterator.get().field;
								void const *parent_element = iterator.get().base_address;
								void *address = iterator.get().address;

								if (tag_block_index_resolve(resource_index, field, address, parent_element) == dest_block)
								{
									long block_index = tag_field_get_block_index(field, address, false);

									if (IN_RANGE(block_index, 0, source_block->count - 1))
									{
										used_elements.bit_vector_set_flag(block_index, true);
									}
									else
									{
										tag_field_set_block_index(field, address, NONE, false);
									}
								}
							}
						}

						array_template<long> old_to_new_block_index_map;

						old_to_new_block_index_map.resize(source_block->count);

						if (old_to_new_block_index_map.count > 0)
						{
							csmemset(old_to_new_block_index_map.elements, NONE, old_to_new_block_index_map.element_size * old_to_new_block_index_map.count);
						}

						for (element_index = 0; element_index < source_block->count; element_index++)
						{
							if (used_elements.bit_vector_test_flag(element_index))
							{
								long new_index = tag_block_add_element(dest_block);

								if (new_index != NONE)
								{
									duplicate_recursive_tag_block(source_block, element_index, dest_block, new_index);
									old_to_new_block_index_map.element(element_index) = new_index;
								}
							}
						}

						match_assert(THIS_FILE, 1590, old_to_new_block_index_map.count==source_block->count);

						tag_block_indexes_adjust(resource_index, dest_block, old_to_new_block_index_map.elements, source_block->count);
					}
					break;
				}
				default:
				{
					match_vwarn(THIS_FILE, 1599, false, NULL);
					break;
				}
			}
		}

		reference->index = resource_index;
		success = true;
	}

	return success;
}

bool scenario_resource_save_end(scenario_resources_definition *resources, bool cancelled, bool save)
{
	long type;

	for (type = 0; type < NUMBER_OF_SCENARIO_RESOURCE_TYPES; type++)
	{
		tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->references, type, tag_reference);

		if (reference->index != NONE)
		{
			if (save)
			{
				tag_save(reference->index);
			}

			tag_reference_set(reference, tag_get_group_tag(reference->index), tag_get_name(reference->index));
		}
	}

	return false;
}

bool scenario_resource_load(long scenario_index, scenario_resources_definition const *resources, scenario_resource_type type)
{
	bool success;

	match_assert(THIS_FILE, 1633, IN_RANGE(type, 0, NUMBER_OF_SCENARIO_RESOURCE_TYPES-1));

	success = false;

	if (IN_RANGE(type, 0, resources->references.count - 1))
	{
		scenario_resource_private_definition *definition = scenario_resource_private_definition_get(type);
		tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->references, type, tag_reference);

		if (reference->index != NONE)
		{
			long resource_index = get_loadable_tag_index(reference->index);
			scenario *scenario = scenario_get(scenario_index);
			void *resource = tag_get(definition->group_tag, resource_index);
			scenario_resource_field_definition const *fields = definition->fields;
			long previous_resource_type_check;
			long field_index;

			/* the indexes have to be right before the blocks with references to them are copied */
			previous_resource_type_check = 0;

			for (field_index = 0; fields[field_index].type != _scenario_resource_field_terminator; field_index++)
			{
				scenario_resource_field_definition const *resource_field = &fields[field_index];
				tag_block *dest_block;

				match_assert(THIS_FILE, 1663, resource_field->type>=previous_resource_type_check);
				previous_resource_type_check = resource_field->type;

				dest_block = (tag_block *)((byte *)scenario + resource_field->scenario_offset);

				switch (resource_field->type)
				{
					case _scenario_resource_field_append_block:
					case _scenario_resource_field_master_block:
					{
						tag_block *source_block = (tag_block *)((byte *)resource + resource_field->resource_offset);
						long *new_indexes;
						long element_index;

						match_assert(THIS_FILE, 1675, source_block->definition==resource_field->definition);
						match_assert(THIS_FILE, 1678, dest_block->definition==resource_field->definition);

						new_indexes = (long *)_alloca(source_block->count * sizeof(long));

						for (element_index = 0; element_index < source_block->count; element_index++)
						{
							switch (resource_field->type)
							{
								case _scenario_resource_field_append_block:
								{
									new_indexes[element_index] = dest_block->count + element_index;
									break;
								}
								case _scenario_resource_field_master_block:
								{
									new_indexes[element_index] = tag_block_find_element(dest_block, source_block, element_index);
									break;
								}
								default:
								{
									match_vwarn(THIS_FILE, 1698, false, NULL);
								}
							}
						}

						tag_block_indexes_adjust(resource_index, source_block, new_indexes, source_block->count);
						break;
					}
				}
			}

			previous_resource_type_check = 0;

			for (field_index = 0; fields[field_index].type != _scenario_resource_field_terminator; field_index++)
			{
				scenario_resource_field_definition const *resource_field = &fields[field_index];
				void *source;
				void *dest;

				match_assert(THIS_FILE, 1717, resource_field->type>=previous_resource_type_check);
				previous_resource_type_check = resource_field->type;

				source = (byte *)resource + resource_field->resource_offset;
				dest = (byte *)scenario + resource_field->scenario_offset;

				switch (resource_field->type)
				{
					case _scenario_resource_field_replace_block:
					{
						tag_block *source_block = (tag_block *)source;
						tag_block *dest_block = (tag_block *)dest;

						match_assert(THIS_FILE, 1729, source_block->definition==resource_field->definition);
						match_assert(THIS_FILE, 1732, dest_block->definition==resource_field->definition);

						tag_block_delete_all_elements(dest_block);
						duplicate_recursive_tag_block_elements(source_block, dest_block);
						break;
					}
					case _scenario_resource_field_replace_data:
					{
						tag_data *source_data = (tag_data *)source;
						tag_data *dest_data = (tag_data *)dest;
						tag_field field;

						match_assert(THIS_FILE, 1743, source_data->definition==resource_field->definition);
						match_assert(THIS_FILE, 1746, dest_data->definition==resource_field->definition);

						field.name = "";
						field.type = _field_data;
						field.definition = source_data->definition;
						tag_field_copy(&field, dest_data, source_data);

						tag_data_definition *data_definition = dest_data->definition;

						if (data_definition->copy_data)
						{
							data_definition->copy_data(scenario, dest_data->address, dest_data->address, dest_data->size, 0);
						}
						break;
					}
					case _scenario_resource_field_append_block:
					{
						tag_block *source_block = (tag_block *)source;
						tag_block *dest_block = (tag_block *)dest;

						match_assert(THIS_FILE, 1769, source_block->definition==resource_field->definition);
						match_assert(THIS_FILE, 1772, dest_block->definition==resource_field->definition);

						duplicate_recursive_tag_block_elements(source_block, dest_block);
						break;
					}
					case _scenario_resource_field_master_block:
					{
						break;
					}
					default:
					{
						match_vwarn(THIS_FILE, 1783, false, NULL);
					}
				}
			}

			tag_unload(resource_index);
			success = true;
		}
		else
		{
			error(_error_silent, "missing scenario resource '%s'", tag_group_get(definition->group_tag)->name);
		}
	}

	return success;
}

char const *scenario_get_scenario_resource_name(scenario_resource_type type)
{
	char const *name = "<unknown type>";

	if (IN_RANGE(type, 0, NUMBER_OF_SCENARIO_RESOURCE_TYPES - 1))
	{
		name = scenario_resource_names[type];
	}

	return name;
}

bool scenario_load_scenario_resources_for_editing(long scenario_index)
{
	bool success = true;

	if (scenario_has_split_scenario_resources(scenario_index))
	{
		scenario *scenario = scenario_get(scenario_index);
		scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);
		long count;
		long type;

		tag_block_delete_all_elements(&scenario->object_names);
		tag_block_delete_all_elements(&scenario->environment_objects);

		count = MIN(resources->references.count, NUMBER_OF_SCENARIO_RESOURCE_TYPES);

		for (type = 0; type < count; type++)
		{
			tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->references, type, tag_reference);
			bool loaded;

			reference->index = tag_load(reference->group_tag, reference->name, FLAG(_tag_load_for_editing_bit) | FLAG(_tag_load_without_children_bit));
			loaded = reference->index != NONE;

			if (!loaded)
			{
				error(_error_silent, "### WARNING scenario '%s' resource failed to load", scenario_get_scenario_resource_name((scenario_resource_type)type));
			}

			success = success && loaded;
		}
	}

	return success;
}

static bool tag_block_match_element_recursive(tag_field const *fields, void *element0, void *element1)
{
	bool match = true;
	tag_field_scan_state state;

	tag_field_scan_state_new(&state, fields, element0);
	tag_field_scan_state_add_all_field_types(&state);

	while (match && tag_field_scan(&state))
	{
		long offset = (byte *)state.address - (byte *)element0;
		void *address0 = (byte *)element0 + offset;
		void *address1 = (byte *)element1 + offset;

		switch (state.field->type)
		{
			case _field_block:
			{
				tag_block *block0 = (tag_block *)address0;
				tag_block *block1 = (tag_block *)address1;

				match = false;

				if (block0->count == block1->count)
				{
					long count = block0->count;
					long index;

					for (index = 0; index < count; index++)
					{
						if (!tag_block_match_element_recursive(block0->definition->current_field_set->field_ptr, tag_block_get_element(block0, index), tag_block_get_element(block1, index)))
						{
							break;
						}
					}

					match = index == count;
				}
				break;
			}
			case _field_tag_reference:
			{
				tag_reference *reference0 = (tag_reference *)address0;
				tag_reference *reference1 = (tag_reference *)address1;

				match = reference0->group_tag == reference1->group_tag
					&& reference0->name_length == reference1->name_length
					&& !strncmp(reference0->name, reference1->name, reference1->name_length);
				break;
			}
			case _field_pad:
			case _field_custom:
			{
				break;
			}
			default:
			{
				match = csmemcmp(address0, address1, tag_field_size(state.field)) == 0;
			}
		}
	}

	return match;
}

static long tag_block_find_element(tag_block *block, tag_block *source_block, long source_index)
{
	void *source_element;
	long index;

	match_assert(THIS_FILE, 1805, block->definition==source_block->definition);

	source_element = tag_block_get_element(source_block, source_index);

	for (index = 0; index < block->count; index++)
	{
		if (tag_block_match_element_recursive(block->definition->current_field_set->field_ptr, tag_block_get_element(block, index), source_element))
		{
			break;
		}
	}

	return index == block->count ? NONE : index;
}

bool scenario_merge_scenario_resources(long scenario_index)
{
	bool success = true;

	if (scenario_has_split_scenario_resources(scenario_index))
	{
		scenario *scenario = scenario_get(scenario_index);
		scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);
		long count;
		long type;

		tag_block_delete_all_elements(&scenario->object_names);
		tag_block_delete_all_elements(&scenario->environment_objects);

		count = resources->references.count;

		for (type = 0; type < count; type++)
		{
			bool loaded = scenario_resource_load(scenario_index, resources, (scenario_resource_type)type);

			if (!loaded)
			{
				error(_error_silent, "### WARNING scenario '%s' resource failed to load", scenario_get_scenario_resource_name((scenario_resource_type)type));
			}

			success = success && loaded;
		}
	}

	return success;
}

bool scenario_merge_hs_source(long scenario_index)
{
	bool success = true;
	scenario *scenario = scenario_get(scenario_index);

	if (scenario_has_split_hs_source(scenario_index))
	{
		tag_block *script_sources = &TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition)->script_sources;
		long count = script_sources->count;
		long source_index;

		tag_block_delete_all_elements(&scenario->hs_source_files);

		for (source_index = 0; source_index < count; source_index++)
		{
			tag_reference *reference = TAG_BLOCK_GET_ELEMENT(script_sources, source_index, tag_reference);

			if (reference->index != NONE || resolve_tag_reference(reference))
			{
				long new_index = tag_block_add_element(&scenario->hs_source_files);
				tag_block *source_block = tag_get_root_block(reference->index);

				if (new_index == NONE || !duplicate_recursive_tag_block(source_block, 0, &scenario->hs_source_files, new_index))
				{
					success = false;
					error(_error_silent, "couldn't merge script files");
					break;
				}

				console_printf("loaded script '%s'", tag_name_strip_path(reference->name));

				if (get_runtime_platform_type() == _runtime_platform_xbox)
				{
					tag_unload(reference->index);
					reference->index = NONE;
				}
			}
			else
			{
				error(_error_silent, "### WARNING missing script file '%s'", tag_name_strip_path(reference->name));
			}
		}
	}

	if (success)
	{
		hs_scenario_clean(scenario);
	}

	return success;
}

static bool scenario_update_split_ai_recursive(long scenario_index, long ai_resource_index, tag_block *scenario_block, tag_block *resource_block, split_ai_action action)
{
	bool success = true;
	c_tag_field_scanner scenario_scanner(scenario_block->definition->current_field_set->field_ptr, scenario_block->address);

	scenario_scanner.add_scan_type(_field_block);

	while (scenario_scanner.next())
	{
		tag_block_definition const *block_definition = (tag_block_definition const *)scenario_scanner.definition();
		c_tag_field_scanner resource_scanner(resource_block->definition->current_field_set->field_ptr, resource_block->address);

		resource_scanner.add_scan_type(_field_block);

		while (resource_scanner.next())
		{
			if (resource_scanner.definition() == block_definition)
			{
				bool recursive = false;
				unsigned long index;

				for (index = 0; index < NUMBEROF(split_ai_recursive_blocks); index++)
				{
					if (split_ai_recursive_blocks[index] == block_definition)
					{
						recursive = action == _split_ai_action_append || (scenario_block->count && action == _split_ai_action_adjust_indexes);
						break;
					}
				}

				if (recursive)
				{
					tag_block *block = (tag_block *)scenario_scanner.address();

					if (((tag_block *)resource_scanner.address())->count > 0)
					{
						match_assert(THIS_FILE, 2649, block_definition->maximum_element_count==1);

						tag_block_resize(block, 1);
						success = scenario_update_split_ai_recursive(scenario_index, ai_resource_index, (tag_block *)scenario_scanner.address(), (tag_block *)resource_scanner.address(), action);
					}
				}
				else
				{
					success = scenario_handle_split_ai_action(scenario_index, ai_resource_index, (tag_block *)scenario_scanner.address(), (tag_block *)resource_scanner.address(), action);
				}

				if (!success)
				{
					error(_error_silent, "### ERROR couldn't copy ai block '%s'", resource_scanner.name());
					break;
				}
			}
		}
	}

	return success;
}

static bool scenario_update_split_ai(long scenario_index, long ai_resource_index, split_ai_action action)
{
	match_assert(THIS_FILE, 2689, scenario_index!=NONE);
	match_assert(THIS_FILE, 2690, ai_resource_index!=NONE);

	return scenario_update_split_ai_recursive(scenario_index, ai_resource_index, tag_get_root_block(scenario_index), tag_get_root_block(ai_resource_index), action);
}

static bool scenario_handle_split_ai_action(long scenario_index, long ai_resource_index, tag_block *scenario_block, tag_block *resource_block, split_ai_action action)
{
	bool success = false;

	switch (action)
	{
		case _split_ai_action_load:
		{
			tag_block_delete_all_elements(scenario_block);
			success = duplicate_recursive_tag_block_elements(resource_block, scenario_block);
			break;
		}
		case _split_ai_action_save:
		{
			tag_block_delete_all_elements(resource_block);
			success = duplicate_recursive_tag_block_elements(scenario_block, resource_block);
			break;
		}
		case _split_ai_action_adjust_indexes:
		{
			if (scenario_block->count && resource_block->count)
			{
				long *new_indexes = (long *)_alloca(resource_block->count * sizeof(long));
				short element_index;

				for (element_index = 0; element_index < resource_block->count; element_index++)
				{
					new_indexes[element_index] = scenario_block->count + element_index;
				}

				tag_block_indexes_adjust(ai_resource_index, resource_block, new_indexes, resource_block->count);
			}

			success = true;
			break;
		}
		case _split_ai_action_append:
		{
			success = duplicate_recursive_tag_block_elements(resource_block, scenario_block);
			break;
		}
		default:
		{
			match_vassert(THIS_FILE, 2745, false, "unsupported split_ai_action");
		}
	}

	return success;
}

bool scenario_has_split_scenario_resources(long scenario_index)
{
	return scenario_get(scenario_index)->scenario_resources.count > 0
		&& TAG_BLOCK_GET_ELEMENT(&scenario_get(scenario_index)->scenario_resources, 0, scenario_resources_definition)->references.count > 0;
}

bool scenario_has_split_hs_source(long scenario_index)
{
	scenario *scenario = scenario_get(scenario_index);

	return scenario_get(scenario_index)->scenario_resources.count > 0
		&& TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition)->script_sources.count;
}

bool scenario_has_split_ai_resources(long scenario_index)
{
	scenario *scenario = scenario_get(scenario_index);

	return scenario_get(scenario_index)->scenario_resources.count > 0
		&& TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition)->ai_resources.count;
}

bool scenario_active_ai_resource_editable(long scenario_index)
{
	bool editable = true;

	if (scenario_has_split_ai_resources(scenario_index))
	{
		scenario *scenario = scenario_get(scenario_index);
		scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);

		if (default_scenario_ai_type < resources->ai_resources.count)
		{
			tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->ai_resources, default_scenario_ai_type, tag_reference);

			editable = !tag_file_read_only(reference->group_tag, reference->name);
		}
	}

	return editable;
}

bool scenario_set_active_ai_resource(long scenario_index, scenario_ai_resource_type type)
{
	bool success = false;

	if (IN_RANGE(type, 0, k_number_of_scenario_ai_types - 1) && scenario_has_split_ai_resources(scenario_index))
	{
		scenario *scenario = scenario_get(scenario_index);
		scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);

		if (type < resources->ai_resources.count)
		{
			tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->ai_resources, type, tag_reference);

			if (resolve_tag_reference(reference))
			{
				success = scenario_update_split_ai(scenario_index, reference->index, _split_ai_action_load);
				tag_unload(reference->index);
			}

			if (success)
			{
				default_scenario_ai_type = type;
			}
			else
			{
				error(_error_silent, "couldn't load ai resource");
			}
		}
		else
		{
			error(_error_silent, "ai resource type '%d' out of range", type);
		}
	}

	return success;
}

bool scenario_merge_ai_resources(long scenario_index, bool for_editing)
{
	if (scenario_has_split_ai_resources(scenario_index))
	{
		if (!for_editing)
		{
			scenario *scenario = scenario_get(scenario_index);
			scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);
			long type;

			for (type = 0; type < resources->ai_resources.count; type++)
			{
				tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->ai_resources, type, tag_reference);

				if (resolve_tag_reference(reference))
				{
					long ai_resource_index = get_loadable_tag_index(reference->index);

					if (type == 0)
					{
						scenario_update_split_ai(scenario_index, ai_resource_index, _split_ai_action_load);
					}
					else
					{
						scenario_update_split_ai(scenario_index, ai_resource_index, _split_ai_action_adjust_indexes);
						scenario_update_split_ai(scenario_index, ai_resource_index, _split_ai_action_append);
					}

					tag_unload(ai_resource_index);
				}
			}
		}
		else
		{
			scenario_set_active_ai_resource(scenario_index, (scenario_ai_resource_type)default_scenario_ai_type);
		}
	}

	return false;
}
