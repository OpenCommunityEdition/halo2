/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/runtime_platform.h"
#include "hs/hs.h"
#include "hs/hs_scenario_definitions.h"
#include "main/console.h"
#include "objects/object_scenario_definitions.h"
#include "scenario/scenario.h"
#include "scenario/scenario_object_definitions.h"
#include "scenario/scenario_resource_definitions.h"
#include "tag_files/files.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "toolbox/tag_helpers.h"
#include "units/vehicles.h"

#include <malloc.h>
#include <stddef.h>
#include <string.h>

#ifdef TAG_BUILD

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\scenario\\scenario_resource_definitions.cpp"

#define HS_SOURCE_FILE_TAG 'hsc*'
#define SCENARIO_AI_RESOURCE_TAG 'ai**'

enum
{
	k_maximum_hs_source_files_per_scenario = 8
};

/* The fields of a resource are sorted by their type. */
enum scenario_resource_field_type
{
	_scenario_resource_block_replace = 1,
	_scenario_resource_data_replace,
	_scenario_resource_block_append,
	_scenario_resource_block_master_by_index,     /* stays in the scenario, the resource only has a copy */
	_scenario_resource_field_terminator = 6
};

enum split_ai_action
{
	_split_ai_delete = 0,
	_split_ai_load,
	_split_ai_save,
	_split_ai_adjust_indexes,
	_split_ai_append,
	NUMBER_OF_SPLIT_AI_ACTIONS
};

/* ---------- types */

struct scenario_resource_reference
{
	tag_reference reference;
};

struct s_hs_source_reference
{
	tag_reference reference;
};

struct s_ai_resource_reference
{
	tag_reference reference;
};

typedef bool (*scenario_resource_match_proc)(void const *element0, void const *element1);

struct scenario_resource_field_definition
{
	scenario_resource_field_type type;
	void const *definition;                       /* tag_block_definition or tag_data_definition */
	long scenario_offset;
	long resource_offset;
	long order;
	scenario_resource_match_proc match;
};

struct s_scenario_ai_resource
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
	tag_block structure_bsp_references;
	tag_block weapon_references;
	tag_block vehicle_references;
	tag_block vehicle_datum_references;
	tag_block mission_dialogue_scenes;
	tag_block flocks;
	tag_block trigger_volume_references;
};


/* ---------- prototypes */

bool hs_initialize_source_file(hs_source_file *source_file, s_file_reference *file);
bool hs_scenario_clean(struct scenario *scenario);

static bool match_structure_bsp_references(void const *element0, void const *element1);
static bool match_tag_references(void const *element0, void const *element1);
static bool match_scenario_vehicles(void const *element0, void const *element1);
static bool match_trigger_volumes(void const *element0, void const *element1);
static long get_loadable_tag_index(long tag_index);
static bool create_hs_source_file(s_file_reference *file, char const *name, tag_reference *reference);
static bool block_is_ai_struct_block(tag_block_definition const *definition);
static bool block_is_ai_master_block(tag_block_definition const *definition);
static bool tag_block_match_element_recursive(tag_field const *fields, void *element0, void *element1);
static long tag_block_find_element(tag_block *block, tag_block *source_block, long source_index, scenario_resource_match_proc match);
static void scenario_resource_field_adjust_indexes(struct scenario *scenario, scenario_resource_field_definition const *resource_field, long resource_index, void *resource);
static void scenario_ai_resource_adjust_master_blocks(long scenario_index, long ai_resource_index);
static bool scenario_handle_split_ai_action(long ai_resource_index, tag_block *scenario_block, tag_block *resource_block, split_ai_action action);
static bool scenario_update_split_ai_recursive(long scenario_index, long ai_resource_index, tag_block *scenario_block, tag_block *resource_block, split_ai_action action);
static bool scenario_update_split_ai(long scenario_index, long ai_resource_index, split_ai_action action);

/* ---------- globals */

extern tag_block_definition scenario_block;
extern tag_block_definition ai_animation_reference_block;
extern tag_block_definition ai_conversation_block;
extern tag_block_definition ai_recording_reference_block;
extern tag_block_definition ai_scene_block;
extern tag_block_definition ai_script_reference_block;
extern tag_block_definition character_palette_block;
extern tag_block_definition cs_script_data_block;
extern tag_block_definition flock_definition_block;
extern tag_block_definition orders_block;
extern tag_block_definition scenario_structure_bsp_reference_block;
extern tag_block_definition scenario_trigger_volume_block;
extern tag_block_definition squad_groups_block;
extern tag_block_definition squads_block;
extern tag_block_definition style_palette_block;
extern tag_block_definition triggers_block;
extern tag_block_definition zone_block;

long default_scenario_ai_type = _scenario_ai_resource0;

static char const *scenario_ai_resource_names[] =
{
	"master",
	"cinematic"
};

/* blocks of the scenario that the ai refers to; the resource only has copies of them */
static scenario_resource_field_definition const scenario_ai_master_blocks[] =
{
	{ _scenario_resource_block_master_by_index, &scenario_structure_bsp_reference_block, offsetof(struct scenario, structure_bsp_references), offsetof(s_scenario_ai_resource, structure_bsp_references), 0, match_structure_bsp_references },
	{ _scenario_resource_block_master_by_index, &scenario_weapon_palette_block, offsetof(struct scenario, weapon_palette), offsetof(s_scenario_ai_resource, weapon_references), 0, match_tag_references },
	{ _scenario_resource_block_master_by_index, &scenario_vehicle_palette_block, offsetof(struct scenario, vehicle_palette), offsetof(s_scenario_ai_resource, vehicle_references), 0, match_tag_references },
	{ _scenario_resource_block_master_by_index, &scenario_vehicle_block, offsetof(struct scenario, vehicles), offsetof(s_scenario_ai_resource, vehicle_datum_references), 0, match_scenario_vehicles },
	{ _scenario_resource_block_master_by_index, &scenario_trigger_volume_block, offsetof(struct scenario, trigger_volumes), offsetof(s_scenario_ai_resource, trigger_volume_references), 0, match_trigger_volumes }
};

TAG_GROUP(scenario_ai_resource, SCENARIO_AI_RESOURCE_TAG, 1, sizeof(s_scenario_ai_resource), FLAG(_tag_group_can_be_reloaded_bit) | FLAG(_tag_group_is_part_of_scenario_bit) | FLAG(5), NONE, NULL)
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
	{ _field_block, "bsp references", &scenario_structure_bsp_reference_block },
	{ _field_block, "weapon references", &scenario_weapon_palette_block },
	{ _field_block, "vehicle references", &scenario_vehicle_palette_block },
	{ _field_block, "vehicle datum references", &scenario_vehicle_block },
	{ _field_block, "mission dialogue scenes", &ai_scene_block },
	{ _field_block, "flocks", &flock_definition_block },
	{ _field_block, "trigger volume references", &scenario_trigger_volume_block },
	FIELD_TERMINATOR
};

/* blocks of one element, whose own blocks are appended */
static tag_block_definition const *split_ai_recursive_blocks[] =
{
	&cs_script_data_block
};

static TAG_REFERENCE_DEFINITION(scenario_resource_reference_definition, NONE);

static TAG_REFERENCE_DEFINITION(scenario_hs_source_reference_definition, HS_SOURCE_FILE_TAG);

tag_reference_definition scenario_ai_resource_reference_definition = { FLAG(_tag_reference_non_resolving_bit), SCENARIO_AI_RESOURCE_TAG, NULL };

TAG_BLOCK(scenario_resource_reference_block, NUMBER_OF_SCENARIO_RESOURCE_TYPES, sizeof(struct scenario_resource_reference), NULL, NULL, NULL)
{
	{ _field_tag_reference, "reference*", &scenario_resource_reference_definition },
	FIELD_TERMINATOR
};

TAG_BLOCK(scenario_hs_source_reference_block, k_maximum_hs_source_files_per_scenario, sizeof(struct s_hs_source_reference), NULL, NULL, NULL)
{
	{ _field_tag_reference, "reference*", &scenario_hs_source_reference_definition },
	FIELD_TERMINATOR
};

TAG_BLOCK(scenario_ai_resource_reference_block, k_number_of_scenario_ai_types, sizeof(struct s_ai_resource_reference), NULL, NULL, NULL)
{
	{ _field_tag_reference, "reference*", &scenario_ai_resource_reference_definition },
	FIELD_TERMINATOR
};

GLOBAL_TAG_BLOCK(scenario_resources_block, 1, sizeof(struct scenario_resources_definition), NULL, NULL, NULL)
{
	{ _field_block, "references*", &scenario_resource_reference_block },
	{ _field_block, "script source*", &scenario_hs_source_reference_block },
	{ _field_block, "ai resources*", &scenario_ai_resource_reference_block },
	FIELD_TERMINATOR
};

/* ---------- code */

char const *scenario_get_ai_type_name(scenario_ai_resource_type type)
{
	char const *name = "<invalid scenario ai resource>";

	if (IN_RANGE(type, 0, k_number_of_scenario_ai_types - 1))
	{
		name = scenario_ai_resource_names[type];
	}

	return name;
}

scenario_ai_resource_type scenario_get_active_ai_type(void)
{
	return (scenario_ai_resource_type)default_scenario_ai_type;
}

bool scenario_unsplit_resources(long scenario_index)
{
	tag_block_delete_all_elements(&((struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index))->scenario_resources);

	return true;
}

bool scenario_has_split_resources(long scenario_index)
{
	return ((struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index))->scenario_resources.count > 0;
}

bool scenario_has_split_scenario_resources(long scenario_index)
{
	return ((struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index))->scenario_resources.count > 0
		&& TAG_BLOCK_GET_ELEMENT(&((struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index))->scenario_resources, 0, scenario_resources_definition)->references.count > 0;
}

bool scenario_has_split_hs_source(long scenario_index)
{
	struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);

	return ((struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index))->scenario_resources.count > 0
		&& TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition)->script_sources.count;
}

bool scenario_has_split_ai_resources(long scenario_index)
{
	struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);

	return ((struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index))->scenario_resources.count > 0
		&& TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition)->ai_resources.count;
}

bool scenario_resource_make_valid_for_scenario(long scenario_index)
{
	struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);

	if (!tag_file_read_only(tag_get_group_tag(scenario_index), tag_get_name(scenario_index)) && !scenario->scenario_resources.count)
	{
		tag_block_add_element(&scenario->scenario_resources);
	}

	return scenario->scenario_resources.count > 0;
}

void scenario_initialize_resource_state(s_scenario_split_resource_state *state)
{
	tag_block_initialize(&state->resources, &scenario_resources_block);
}

void scenario_save_resource_state(long scenario_index, s_scenario_split_resource_state *state)
{
	struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);

	tag_block_delete_all_elements(&state->resources);
	duplicate_recursive_tag_block_elements(&scenario->scenario_resources, &state->resources);
}

void scenario_restore_resource_state(long scenario_index, s_scenario_split_resource_state const *state)
{
	struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);

	tag_block_delete_all_elements(&scenario->scenario_resources);
	duplicate_recursive_tag_block_elements(&state->resources, &scenario->scenario_resources);
}

void scenario_destroy_resource_state(s_scenario_split_resource_state *state)
{
	tag_block_delete_all_elements(&state->resources);
}

bool scenario_merge_hs_source(long scenario_index)
{
	bool success = true;
	struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);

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

bool scenario_unsplit_hs_source(long scenario_index)
{
	if (scenario_has_split_hs_source(scenario_index))
	{
		struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);
		scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);

		tag_block_delete_all_elements(&resources->script_sources);
	}

	return true;
}

bool scenario_active_ai_resource_editable(long scenario_index)
{
	bool editable = true;

	if (scenario_has_split_ai_resources(scenario_index))
	{
		struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);
		scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);

		if (default_scenario_ai_type < resources->ai_resources.count)
		{
			tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->ai_resources, default_scenario_ai_type, tag_reference);

			editable = !tag_file_read_only(reference->group_tag, reference->name);
		}
	}

	return editable;
}

static bool match_structure_bsp_references(void const *element0, void const *element1)
{
	scenario_structure_bsp_reference const *reference0 = (scenario_structure_bsp_reference const *)element0;
	scenario_structure_bsp_reference const *reference1 = (scenario_structure_bsp_reference const *)element1;

	return reference0->structure_bsp.group_tag == reference1->structure_bsp.group_tag
		&& reference0->structure_bsp.name_length == reference1->structure_bsp.name_length
		&& !strncmp(reference0->structure_bsp.name, reference1->structure_bsp.name, reference1->structure_bsp.name_length);
}

static bool match_tag_references(void const *element0, void const *element1)
{
	tag_reference const *reference0 = (tag_reference const *)element0;
	tag_reference const *reference1 = (tag_reference const *)element1;

	return reference0->group_tag == reference1->group_tag
		&& reference0->name_length == reference1->name_length
		&& !strncmp(reference0->name, reference1->name, reference1->name_length);
}

static bool match_scenario_vehicles(void const *element0, void const *element1)
{
	return ((s_scenario_vehicle const *)element0)->object.object_identifier.is_equal(&((s_scenario_vehicle const *)element1)->object.object_identifier);
}

static bool match_trigger_volumes(void const *element0, void const *element1)
{
	return ((scenario_trigger_volume const *)element0)->name == ((scenario_trigger_volume const *)element1)->name;
}

static long get_loadable_tag_index(long tag_index)
{
	long loadable_tag_index = tag_index;

	if (get_runtime_platform_type() != _runtime_platform_xbox)
	{
		loadable_tag_index = tag_copy(tag_index);
	}

	match_assert(THIS_FILE, 1743, loadable_tag_index!=NONE);

	tag_load_children(loadable_tag_index);

	return loadable_tag_index;
}

static bool create_hs_source_file(s_file_reference *file, char const *name, tag_reference *reference)
{
	bool success = false;

	tag_reference_set(reference, HS_SOURCE_FILE_TAG, name);

	if (!tag_file_exists(HS_SOURCE_FILE_TAG, name))
	{
		reference->index = tag_new(HS_SOURCE_FILE_TAG, name);

		if (reference->index != NONE)
		{
			hs_source_file *source_file = (hs_source_file *)tag_get(HS_SOURCE_FILE_TAG, reference->index);

			success = hs_initialize_source_file(source_file, file) && tag_save(reference->index);
		}
	}
	else
	{
		success = true;
	}

	return success;
}

static bool block_is_ai_struct_block(tag_block_definition const *definition)
{
	bool result = false;
	unsigned long index;

	for (index = 0; index < NUMBEROF(split_ai_recursive_blocks); index++)
	{
		if (split_ai_recursive_blocks[index] == definition)
		{
			result = true;
			break;
		}
	}

	return result;
}

static bool block_is_ai_master_block(tag_block_definition const *definition)
{
	bool result = false;
	unsigned long index;

	for (index = 0; index < NUMBEROF(scenario_ai_master_blocks); index++)
	{
		if (scenario_ai_master_blocks[index].definition == definition)
		{
			result = true;
			break;
		}
	}

	return result;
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

static long tag_block_find_element(tag_block *block, tag_block *source_block, long source_index, scenario_resource_match_proc match)
{
	void *source_element;
	long index;

	match_assert(THIS_FILE, 2739, block->definition==source_block->definition);

	source_element = tag_block_get_element(source_block, source_index);

	for (index = 0; index < block->count; index++)
	{
		if ((match && match(tag_block_get_element(block, index), source_element))
			|| tag_block_match_element_recursive(block->definition->current_field_set->field_ptr, tag_block_get_element(block, index), source_element))
		{
			break;
		}
	}

	return index == block->count ? NONE : index;
}

static void scenario_resource_field_adjust_indexes(struct scenario *scenario, scenario_resource_field_definition const *resource_field, long resource_index, void *resource)
{
	tag_block *dest_block = (tag_block *)((byte *)scenario + resource_field->scenario_offset);

	switch (resource_field->type)
	{
	case _scenario_resource_block_append:
	case _scenario_resource_block_master_by_index:
		{
			tag_block *source_block = (tag_block *)((byte *)resource + resource_field->resource_offset);
			long *new_indexes;
			long element_index;

			match_assert(THIS_FILE, 1838, source_block->definition==resource_field->definition);
			match_assert(THIS_FILE, 1841, dest_block->definition==resource_field->definition);

			new_indexes = (long *)_alloca(source_block->count * sizeof(long));

			for (element_index = 0; element_index < source_block->count; element_index++)
			{
				switch (resource_field->type)
				{
				case _scenario_resource_block_append:
					new_indexes[element_index] = dest_block->count + element_index;
					break;
				case _scenario_resource_block_master_by_index:
					new_indexes[element_index] = tag_block_find_element(dest_block, source_block, element_index, resource_field->match);
					break;
				default:
					match_vwarn(THIS_FILE, 1861, false, NULL);
					break;
				}
			}

			tag_block_indexes_adjust(resource_index, source_block, new_indexes, source_block->count);
			break;
		}
	}
}

/* ---------- ai resources */

static void scenario_ai_resource_adjust_master_blocks(long scenario_index, long ai_resource_index)
{
	s_scenario_ai_resource *ai_resource = (s_scenario_ai_resource *)tag_get(SCENARIO_AI_RESOURCE_TAG, ai_resource_index);
	struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);
	long field_index;

	for (field_index = 0; field_index < NUMBEROF(scenario_ai_master_blocks); field_index++)
	{
		scenario_resource_field_definition const *resource_field = &scenario_ai_master_blocks[field_index];
		tag_block *resource_block;
		tag_block *scenario_block;

		match_assert(THIS_FILE, 3601, resource_field->type==_scenario_resource_block_master_by_index);

		resource_block = (tag_block *)((byte *)ai_resource + resource_field->resource_offset);
		scenario_block = (tag_block *)((byte *)scenario + resource_field->scenario_offset);

		/* a resource of an older version has no copies */
		if (resource_block->count == 0 && scenario_block->count > 0)
		{
			duplicate_recursive_tag_block_elements(scenario_block, resource_block);
		}

		scenario_resource_field_adjust_indexes(scenario, resource_field, ai_resource_index, ai_resource);
	}
}

static bool scenario_handle_split_ai_action(long ai_resource_index, tag_block *scenario_block, tag_block *resource_block, split_ai_action action)
{
	bool success = false;

	if (action != _split_ai_save && block_is_ai_master_block(scenario_block->definition))
	{
		success = true;
	}
	else
	{
		switch (action)
		{
		case _split_ai_delete:
			tag_block_delete_all_elements(scenario_block);
			success = true;
			break;
		case _split_ai_load:
			tag_block_delete_all_elements(scenario_block);
			success = duplicate_recursive_tag_block_elements(resource_block, scenario_block);
			break;
		case _split_ai_save:
			tag_block_delete_all_elements(resource_block);
			success = duplicate_recursive_tag_block_elements(scenario_block, resource_block);
			break;
		case _split_ai_adjust_indexes:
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
		case _split_ai_append:
			success = duplicate_recursive_tag_block_elements(resource_block, scenario_block);
			break;
		default:
			match_vassert(THIS_FILE, 3823, false, "unsupported split_ai_action");
			break;
		}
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
				if (block_is_ai_struct_block(block_definition) && (action == _split_ai_append || (scenario_block->count && action == _split_ai_adjust_indexes)))
				{
					tag_block *block = (tag_block *)scenario_scanner.address();

					if (((tag_block *)resource_scanner.address())->count > 0)
					{
						match_assert(THIS_FILE, 3693, block_definition->maximum_element_count==1);

						tag_block_resize(block, 1);
						success = scenario_update_split_ai_recursive(scenario_index, ai_resource_index, (tag_block *)scenario_scanner.address(), (tag_block *)resource_scanner.address(), action);
					}
				}
				else
				{
					success = scenario_handle_split_ai_action(ai_resource_index, (tag_block *)scenario_scanner.address(), (tag_block *)resource_scanner.address(), action);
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
	match_assert(THIS_FILE, 3733, action!=_split_ai_delete);
	match_assert(THIS_FILE, 3734, scenario_index!=NONE);
	match_assert(THIS_FILE, 3735, ai_resource_index!=NONE);

	if (action != _split_ai_save)
	{
		scenario_ai_resource_adjust_master_blocks(scenario_index, ai_resource_index);
	}

	return scenario_update_split_ai_recursive(scenario_index, ai_resource_index, tag_get_root_block(scenario_index), tag_get_root_block(ai_resource_index), action);
}

bool scenario_delete_split_ai(struct scenario *scenario)
{
	tag_block scenario_root_block;
	tag_block resource_block;

	tag_block_initialize(&scenario_root_block, &scenario_block);
	scenario_root_block.count = 1;
	scenario_root_block.address = scenario;
	tag_block_initialize(&resource_block, &scenario_ai_resource_block);

	return scenario_update_split_ai_recursive(NONE, NONE, &scenario_root_block, &resource_block, _split_ai_delete);
}

bool scenario_set_active_ai_resource(long scenario_index, scenario_ai_resource_type type)
{
	bool success = false;

	if (IN_RANGE(type, 0, k_number_of_scenario_ai_types - 1) && scenario_has_split_ai_resources(scenario_index))
	{
		struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);
		scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);

		if (type < resources->ai_resources.count)
		{
			tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->ai_resources, type, tag_reference);

			if (resolve_tag_reference(reference))
			{
				success = scenario_update_split_ai(scenario_index, reference->index, _split_ai_load);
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

bool scenario_save_ai_resource(long scenario_index, scenario_ai_resource_type type)
{
	bool success = false;

	if (IN_RANGE(type, 0, k_number_of_scenario_ai_types - 1))
	{
		if (scenario_has_split_ai_resources(scenario_index))
		{
			long ai_resource_index = tag_new(SCENARIO_AI_RESOURCE_TAG, "");

			if (ai_resource_index != NONE)
			{
				success = scenario_update_split_ai(scenario_index, ai_resource_index, _split_ai_save);

				if (success)
				{
					struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);
					scenario_resources_definition *resources = TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition);

					if (type < resources->ai_resources.count)
					{
						tag_reference *reference = TAG_BLOCK_GET_ELEMENT(&resources->ai_resources, type, tag_reference);
						long loaded_index = tag_loaded_exact(reference->group_tag, reference->name);

						if (loaded_index != NONE)
						{
							tag_unload(loaded_index);
						}

						success = tag_rename(ai_resource_index, reference->name) && tag_save(ai_resource_index);

						if (!success)
						{
							error(_error_silent, "couldn't save ai resource");
						}
					}
					else
					{
						error(_error_silent, "ai resource type '%d' out of range", type);
					}
				}
				else
				{
					error(_error_silent, "problem updating ai resource", type);
				}

				tag_unload(ai_resource_index);
			}
		}
	}

	return success;
}

bool scenario_split_ai_resources(long scenario_index, scenario_ai_resource_type type)
{
	bool success = false;

	bool valid = IN_RANGE(type, 0, k_number_of_scenario_ai_types - 1) && scenario_resource_make_valid_for_scenario(scenario_index);

	if (valid)
	{
		bool scenario_exists = tag_exists(tag_get_group_tag(scenario_index), tag_get_name(scenario_index));
		struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);
		tag_block *ai_resources = &TAG_BLOCK_GET_ELEMENT(&scenario->scenario_resources, 0, scenario_resources_definition)->ai_resources;

		if (ai_resources->count < k_number_of_scenario_ai_types || !scenario_exists)
		{
			long index = scenario_exists ? ai_resources->count : 0;

			if (tag_block_resize(ai_resources, k_number_of_scenario_ai_types))
			{
				for (; index < k_number_of_scenario_ai_types; index++)
				{
					tag_reference *reference = TAG_BLOCK_GET_ELEMENT(ai_resources, index, tag_reference);
					char const *scenario_name = tag_get_name(scenario_index);
					char name[k_maximum_filename_length];

					csstrnzcpy(name, scenario_name, sizeof(name));

					if (strrchr(name, '\\'))
					{
						*strrchr(name, '\\') = '\0';
					}
					else
					{
						name[0] = '\0';
					}

					csstrnzcat(name, "\\ai_resources\\", sizeof(name));
					csstrnzcat(name, tag_name_strip_path(scenario_name), sizeof(name));
					csstrnzcat(name, "_", sizeof(name));
					csstrnzcat(name, scenario_ai_resource_names[index], sizeof(name));
					tag_reference_set(reference, SCENARIO_AI_RESOURCE_TAG, name);

					if (!resolve_tag_reference(reference))
					{
						reference->index = tag_new(SCENARIO_AI_RESOURCE_TAG, name);

						if (!tag_save(reference->index))
						{
							error(_error_silent, "couldn't save out ai resource '%s'", scenario_ai_resource_names[index]);
						}
					}

					if (reference->index != NONE)
					{
						tag_unload(reference->index);
					}
				}
			}
			else
			{
				error(_error_silent, "couldn't resize ai resource block");
			}
		}

		if (scenario_save_ai_resource(scenario_index, type))
		{
			default_scenario_ai_type = type;
			success = true;
		}
		else
		{
			error(_error_silent, "couldn't save out ai resource");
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
			struct scenario *scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);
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
						scenario_update_split_ai(scenario_index, ai_resource_index, _split_ai_load);
					}
					else
					{
						scenario_update_split_ai(scenario_index, ai_resource_index, _split_ai_adjust_indexes);
						scenario_update_split_ai(scenario_index, ai_resource_index, _split_ai_append);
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

	return true;
}

#endif // TAG_BUILD
