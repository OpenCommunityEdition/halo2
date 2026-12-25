/* ---------- headers */

#include "cseries/cseries.h"
#include "animations/animation_definitions.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "cache/cache_file_builder.h"
#include "cache/cache_files.h"
#include "cache/predicted_resources.h"
#include "cseries/cseries_errors.h"
#include "items/item_definitions.h"
#include "items/weapon_definitions.h"
#include "memory/array.h"
#include "memory/resource_database.h"
#include "models/render_model_definitions.h"
#include "objects/object_definitions.h"
#include "physics/collision_model_definitions.h"
#include "physics/physics_model_definitions.h"
#include "rasterizer/rasterizer_vertex_buffers.h"
#include "scenario/scenario.h"
#include "shaders/shader_definitions.h"
#include "sound/sound_classes.h"
#include "sound/sound_effect_template_definitions.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_lightmap_definitions.h"
#include "tag_files/files.h"
#include "tag_files/tag_field_scan.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

#include <map>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\cache\\cache_file_builder.cpp"

enum
{
	/* Where the xbox loads the tags. */
	k_tag_cache_base_address = 0x80061000
};

enum
{
	MAXIMUM_SIMULTANEOUS_TAG_INSTANCES = 10000
};

enum
{
	k_maximum_simulation_definition_table_elements = 512
};

enum
{
	_tag_memory_tag_field = 0,
	_tag_memory_string,
	_tag_memory_padding,
	_tag_memory_tag_splat,
	_tag_memory_infidel,
	_tag_memory_bitmap,
	_tag_memory_low_detail_bitmap,
	_tag_memory_sound,
	_tag_memory_vertex_buffer,
	_tag_memory_geometry,
	_tag_memory_shared,
	_tag_memory_duplicate,
	_tag_memory_total,
	k_tag_memory_count
};

enum
{
	k_tag_memory_name_length = 1024,
	k_tag_memory_line_length = 230
};

/* ---------- macros */

#define ALIGN_UP(value, bits) (((value) + MASK(bits)) & ~MASK(bits))
#define ALIGN_STREAM(stream) (((unsigned long)(stream) & 3) ? (byte *)(((unsigned long)(stream) | 3) + 1) : (stream))

/* ---------- types */

/* What is left of a block, a data and a reference in the cache file. */
struct s_cache_file_tag_block
{
	long count;
	unsigned long address;
};

struct s_cache_file_tag_data
{
	long size;
	unsigned long address;
};

struct s_cache_file_tag_reference
{
	unsigned long group_tag;
	long index;
};

/* What a tag takes in the cache file. */
struct tag_memory_instance
{
	long memory_usage[k_tag_memory_count];
};

/* What all blocks or data of a definition take in the tags of a group. */
struct tag_memory_block
{
	tag_block_definition const *block_definition;
	tag_data_definition const *data_definition;
	long tag_block_count;
	long tag_block_element_count;
	long tag_block_field_size;
	long tag_block_padding_size;
	long tag_data_count;
	long tag_data_size;
};

struct tag_memory_group
{
	unsigned long group_tag;
	array_template<tag_memory_block> blocks;
};

/* How often the blocks of a definition are in the cache file, and what they take. */
struct s_block_memory
{
	long count;
	long size;
};

/* A file that is copied to the xbox. The first and the last member are always 0 here. */
struct s_xbox_sync_file
{
	long unknown0;
	char const *source_path;
	char const *destination_path;
	bool unknownc;
};

/* ---------- prototypes */

bool build_cache_file(char const *scenario_name, long minor_version);
void build_cache_file_for_scenario_and_sync(char **arguments);
void build_cache_file_for_scenario_and_run(char **arguments);
void build_cache_file_for_scenario_language_version(char **arguments);

void build_cache_file_printf(char const *format, ...);
static void build_cache_file_vprintf(char const *format, va_list arguments);
bool build_cache_file_cull_tags(void);
bool build_simulation_definition_table(void);
bool build_object_predicted_resources(void);
bool build_shader_predicted_resources(void);
bool build_first_person_weapon_predicted_resources(void);
bool build_scenario_predicted_resources(void);
void build_cache_file_reset_bitmap_hardware_formats(void);
bool build_cache_file_strip_debug_geometry(void);
static bool find_shared_block(void const *block, long block_size, unsigned long virtual_base_address, unsigned long *in_out_virtual_base_address);
static tag_memory_group *find_tag_memory_group(unsigned long group_tag);
static tag_memory_block *find_tag_memory_block(long tag_index, tag_block_definition const *block_definition);
static tag_memory_block *find_tag_memory_data(long tag_index, tag_data_definition const *data_definition);
static void attribute_tag_memory(long tag_index, long memory_type, long memory_size);
static void attribute_block_memory(tag_memory_block *block_memory, long element_count, long field_size);
static void attribute_block_padding(tag_memory_block *block_memory, long padding_size);
static void attribute_data_memory(tag_memory_block *block_memory, long data_size);
void dump_tag_memory(tag_memory_instance *instances);
void dump_sound_memory(void);
void dump_scenario_tags(void);
void dump_group_memory(void);
void dump_block_memory(void);

char const *tag_name_strip_path(char const *name);
bool file_reference_create_temporary(s_file_reference *reference);
bool game_launch_file_write(char const *map_name, unsigned long flags, char const *options, char const *path);
bool runtime_platform_set_language_by_name(char const *language_name);
bool xbox_sync_files(s_xbox_sync_file const *files, long file_count, bool report);
void xbox_reboot_to_cache_build(void);
void predicted_resources_clear(tag_block *predicted_resources);
void predicted_resources_add_resource(tag_block *predicted_resources, short type, long tag_index, short resource_index);
void predicted_resources_add_resources_from_model_tag(tag_block *predicted_resources, long model_index, bool add_geometry, bool add_bitmaps);
void predicted_resources_add_resources_from_render_model_tag(tag_block *predicted_resources, long render_model_index, bool add_geometry, bool add_bitmaps);
void predicted_resources_add_resources_from_shader_tag(tag_block *predicted_resources, long shader_index);
void predicted_resources_add_resources_from_effect_tag(tag_block *predicted_resources, long effect_index);
void predicted_resources_add_resources_from_weapon_tag(tag_block *predicted_resources, long weapon_index);

/* ---------- globals */

extern tag_block_definition syntax_datum_block;
extern tag_data_definition hs_string_data_definition;

char const *k_tag_memory_names[k_tag_memory_count] =
{
	"tag",
	"string",
	"padding",
	"tag splat",
	"infidel",
	"bitmap",
	"lowdetail",
	"sound",
	"vertices",
	"geometry",
	"shared",
	"duplicate",
	"total"
};

static array_template<tag_memory_group> tag_memory_groups;

static long sound_class_sizes[NUMBER_OF_SOUND_CLASSES];
static long sound_class_permutation_counts[NUMBER_OF_SOUND_CLASSES];
static tag_memory_instance tag_memory_instances[MAXIMUM_SIMULTANEOUS_TAG_INSTANCES];
static s_file_reference log_file;
static bool log_file_open;
static long total_string_size;
static long shared_block_size;
static s_resource_database *shared_block_database;
static std::map<tag_block_definition const *, long> shared_tag_blocks;
static std::map<tag_data_definition const *, long> shared_tag_data;
static std::map<tag_block_definition const *, s_block_memory> tag_block_memory;

/* ---------- code */

bool build_cache_file_cull_tags(void)
{
	tag_block_delete_all_elements(&global_scenario_get()->hs_source_files);
	tag_block_delete_all_elements(&global_scenario_get()->comments);
	tag_block_delete_all_elements(&global_scenario_get()->decorators);

	return true;
}

static bool __cdecl simulation_definition_sort_proc(void const *a, void const *b, void const *context)
{
	return *(unsigned long const *)a > *(unsigned long const *)b;
}

/* The table of the definitions that the simulation sends over the network: an index in it is shorter than the index of a tag. */
bool build_simulation_definition_table(void)
{
	bool success = false;
	scenario *scenario = global_scenario_try_and_get();

	if (scenario)
	{
		unsigned long group_tags[] = { WEAPON_DEFINITION_TAG, DAMAGE_EFFECT_DEFINITION_TAG, OBJECT_DEFINITION_TAG, PROJECTILE_DEFINITION_TAG, ITEM_DEFINITION_TAG };
		long table_size = 0;
		long definition_element_count = 0;

		for (long group_index = 0; group_index < NUMBEROF(group_tags); group_index++)
		{
			tag_iterator iterator;

			tag_iterator_new(&iterator, group_tags[group_index]);

			while (tag_iterator_next(&iterator) != NONE)
			{
				table_size++;
			}
		}

		if (table_size < k_maximum_simulation_definition_table_elements)
		{
			tag_block *table = &scenario->simulation_definition_table;

			tag_block_resize(table, table_size);

			for (long group_index = 0; group_index < NUMBEROF(group_tags); group_index++)
			{
				tag_iterator iterator;
				long tag_index;

				tag_iterator_new(&iterator, group_tags[group_index]);

				while ((tag_index = tag_iterator_next(&iterator)) != NONE)
				{
					*TAG_BLOCK_GET_ELEMENT(table, definition_element_count, long) = tag_index;
					definition_element_count++;
				}
			}

			match_assert(THIS_FILE, 1530, definition_element_count == table_size);
			qsort_elements(TAG_BLOCK_GET_ELEMENT(table, 0, long), table_size, sizeof(long), simulation_definition_sort_proc, NULL);
			success = true;
		}
	}

	return success;
}

bool build_object_predicted_resources(void)
{
	tag_iterator iterator;
	long object_definition_index;

	tag_iterator_new(&iterator, OBJECT_DEFINITION_TAG);

	while ((object_definition_index = tag_iterator_next(&iterator)) != NONE)
	{
		struct object_definition *definition = (struct object_definition *)tag_get(OBJECT_DEFINITION_TAG, object_definition_index);

		predicted_resources_clear(&definition->object.predicted_resources);
		predicted_resources_add_resources_from_model_tag(&definition->object.predicted_resources, definition->object.model.index, true, true);
	}

	return true;
}

bool build_shader_predicted_resources(void)
{
	tag_iterator iterator;
	long shader_index;

	tag_iterator_new(&iterator, SHADER_DEFINITION_TAG);

	while ((shader_index = tag_iterator_next(&iterator)) != NONE)
	{
		s_shader_definition *definition = (s_shader_definition *)tag_get(SHADER_DEFINITION_TAG, shader_index);

		predicted_resources_clear(&definition->predicted_resources);
		predicted_resources_add_resources_from_shader_tag(&definition->predicted_resources, shader_index);
	}

	return true;
}

bool build_first_person_weapon_predicted_resources(void)
{
	tag_iterator iterator;
	long weapon_definition_index;

	tag_iterator_new(&iterator, WEAPON_DEFINITION_TAG);

	while ((weapon_definition_index = tag_iterator_next(&iterator)) != NONE)
	{
		struct weapon_definition *definition = (struct weapon_definition *)tag_get(WEAPON_DEFINITION_TAG, weapon_definition_index);
		tag_block *predicted_resources = &definition->weapon.predicted_resources;

		predicted_resources_clear(predicted_resources);
		predicted_resources_add_resources_from_weapon_tag(predicted_resources, weapon_definition_index);

		for (long character_type = 0; character_type < definition->weapon.interface_definition.first_person.count; character_type++)
		{
			weapon_first_person_interface_definition *first_person = TAG_BLOCK_GET_ELEMENT(&definition->weapon.interface_definition.first_person, character_type, weapon_first_person_interface_definition);

			if (first_person->model.index != NONE)
			{
				predicted_resources_add_resources_from_render_model_tag(predicted_resources, first_person->model.index, true, false);
			}
		}

		predicted_resources_add_resources_from_effect_tag(predicted_resources, definition->weapon.ready_effect.index);
		predicted_resources_add_resources_from_effect_tag(predicted_resources, definition->weapon.overheated_effect.index);

		for (short barrel_index = 0; barrel_index < definition->weapon.barrels.count; barrel_index++)
		{
			weapon_barrel_definition *barrel = TAG_BLOCK_GET_ELEMENT(&definition->weapon.barrels, barrel_index, weapon_barrel_definition);

			for (short firing_effect_index = 0; firing_effect_index < barrel->firing_effects.count; firing_effect_index++)
			{
				barrel_firing_effect *firing_effect = TAG_BLOCK_GET_ELEMENT(&barrel->firing_effects, firing_effect_index, barrel_firing_effect);

				predicted_resources_add_resources_from_effect_tag(predicted_resources, firing_effect->effects[_weapon_barrel_effect_firing_effect].index);
				predicted_resources_add_resources_from_effect_tag(predicted_resources, firing_effect->effects[_weapon_barrel_effect_overheated_effect].index);
				predicted_resources_add_resources_from_effect_tag(predicted_resources, firing_effect->effects[_weapon_barrel_effect_empty_effect].index);
			}
		}
	}

	return true;
}

/* the game begins with no hardware format in use */
void build_cache_file_reset_bitmap_hardware_formats(void)
{
	tag_iterator iterator;
	long bitmap_group_index;

	tag_iterator_new(&iterator, BITMAP_GROUP_TAG);

	while ((bitmap_group_index = tag_iterator_next(&iterator)) != NONE)
	{
		bitmap_group *group = (bitmap_group *)tag_get(BITMAP_GROUP_TAG, bitmap_group_index);

		for (long bitmap_index = 0; bitmap_index < group->bitmaps.count; bitmap_index++)
		{
			TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data)->hardware_format_lruv_age = 0;
		}
	}
}

/* one table for the tags of the scenario, one for each structure bsp */
void dump_tag_memory(tag_memory_instance *instances)
{
	s_file_reference file;
	unsigned long error_code;

	create_report_file_reference(&file, "tag_memory.txt");

	if (file_create(&file) && file_open(&file, FLAG(_permission_write_bit), &error_code))
	{
		scenario *scenario = global_scenario_try_and_get();
		long pass_count = (scenario ? scenario->structure_bsp_references.count : 0) + 1;

		for (long pass_index = 0; pass_index < pass_count; pass_index++)
		{
			tag_memory_instance total;
			char totals_name[k_tag_memory_name_length];
			long memory_type;

			csmemset(&total, 0, sizeof(total));

			for (tag_group *group = tag_group_get_next(NULL); group; group = tag_group_get_next(group))
			{
				bool structure_bsp_group = group->group_tag == STRUCTURE_BSP_TAG || group->group_tag == STRUCTURE_LIGHTMAP_TAG;

				if ((pass_index == 0 && !structure_bsp_group) || (pass_index > 0 && structure_bsp_group))
				{
					tag_memory_instance group_total;
					long tag_count = 0;

					csmemset(&group_total, 0, sizeof(group_total));

					if (group->child_count == 0)
					{
						tag_iterator iterator;
						long tag_index;

						tag_iterator_new(&iterator, group->group_tag);

						while ((tag_index = tag_iterator_next(&iterator)) != NONE)
						{
							bool dump_tag = true;

							if (structure_bsp_group)
							{
								scenario_structure_bsp_reference *reference = TAG_BLOCK_GET_ELEMENT(&scenario->structure_bsp_references, pass_index - 1, scenario_structure_bsp_reference);

								dump_tag = tag_index == reference->structure_bsp.index || tag_index == reference->structure_lightmap.index;
							}

							if (dump_tag)
							{
								match_assert(THIS_FILE, 4466, DATUM_INDEX_TO_ABSOLUTE_INDEX(tag_index)>=0 && DATUM_INDEX_TO_ABSOLUTE_INDEX(tag_index)<MAXIMUM_SIMULTANEOUS_TAG_INSTANCES);
								tag_memory_instance *instance = &instances[DATUM_INDEX_TO_ABSOLUTE_INDEX(tag_index)];

								if (tag_count == 0)
								{
									file_printf(&file, "%-100s", group->name);

									for (memory_type = 0; memory_type < k_tag_memory_count; memory_type++)
									{
										file_printf(&file, " % 9s", k_tag_memory_names[memory_type]);
									}

									file_printf(&file, "\r\n");
								}

								file_printf(&file, "% 100s", tag_get_name(tag_index));

								for (memory_type = 0; memory_type < k_tag_memory_count; memory_type++)
								{
									file_printf(&file, " % 9d", instance->memory_usage[memory_type]);
									group_total.memory_usage[memory_type] += instance->memory_usage[memory_type];
									total.memory_usage[memory_type] += instance->memory_usage[memory_type];
								}

								file_printf(&file, "\r\n");
								tag_count++;
							}
						}

						if (tag_count > 0)
						{
							char group_totals_name[k_tag_memory_name_length];

							csnzprintf(group_totals_name, sizeof(group_totals_name), "%s totals for %d tags", group->name, tag_count);
							file_printf(&file, "% 100s", group_totals_name);

							for (memory_type = 0; memory_type < k_tag_memory_count; memory_type++)
							{
								file_printf(&file, " % 9d", group_total.memory_usage[memory_type]);
							}

							file_printf(&file, "\r\n\r\n");
						}
					}
				}
			}

			if (pass_index == 0)
			{
				csstrnzcpy(totals_name, "totals for scenario tags:", sizeof(totals_name));
			}
			else
			{
				long reference_index = pass_index - 1;
				scenario_structure_bsp_reference *reference = TAG_BLOCK_GET_ELEMENT(&scenario->structure_bsp_references, reference_index, scenario_structure_bsp_reference);

				csnzprintf(totals_name, sizeof(totals_name), "totals for structure bsp #%d (%s):", reference_index, reference->structure_bsp.name);
			}

			file_printf(&file, "%-100s", totals_name);

			for (memory_type = 0; memory_type < k_tag_memory_count; memory_type++)
			{
				file_printf(&file, " % 9s", k_tag_memory_names[memory_type]);
			}

			file_printf(&file, "\r\n");
			file_printf(&file, "% 100s", "");

			for (memory_type = 0; memory_type < k_tag_memory_count; memory_type++)
			{
				file_printf(&file, " % 9d", total.memory_usage[memory_type]);
			}

			file_printf(&file, "\r\n");

			for (long character_index = 0; character_index < k_tag_memory_line_length; character_index++)
			{
				file_printf(&file, "=");
			}

			file_printf(&file, "\r\n\r\n");
		}

		file_close(&file);
	}
}

void dump_sound_memory(void)
{
	s_file_reference file;
	unsigned long error_code;

	create_report_file_reference(&file, "sound_memory.txt");

	if (file_create(&file) && file_open(&file, FLAG(_permission_write_bit), &error_code))
	{
		file_printf(&file, "% 40s: % 9s % 18s\r\n", "sound class", "size", "permutations");

		for (long class_index = 0; class_index < NUMBER_OF_SOUND_CLASSES; class_index++)
		{
			if (sound_class_permutation_counts[class_index])
			{
				file_printf(&file, "% 40s: % 9d % 9d\r\n", sound_class_names[class_index], sound_class_sizes[class_index], sound_class_permutation_counts[class_index]);
			}
		}

		file_close(&file);
	}
}

void dump_scenario_tags(void)
{
	s_file_reference file;
	unsigned long error_code = 0;

	create_report_file_reference(&file, "scenario_tags.txt");

	if (file_create(&file) && file_open(&file, FLAG(_permission_write_bit), &error_code))
	{
		tag_iterator iterator;
		long tag_index;

		tag_iterator_new(&iterator, NONE);

		while ((tag_index = tag_iterator_next(&iterator)) != NONE)
		{
			match_assert(THIS_FILE, 4705, IN_RANGE(DATUM_INDEX_TO_ABSOLUTE_INDEX(tag_index), 0, MAXIMUM_SIMULTANEOUS_TAG_INSTANCES-1));

			file_printf(&file, "%08x:%s.%s\r\n", tag_index, tag_get_name(tag_index), tag_group_get(tag_get_group_tag(tag_index))->name);
		}

		file_close(&file);
	}
}

void build_cache_file_printf(char const *format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	build_cache_file_vprintf(format, arguments);
	va_end(arguments);
}

/* also into the log of the build, if there is one */
static void build_cache_file_vprintf(char const *format, va_list arguments)
{
	char buffer[1024];

	buffer[0] = '\0';
	cvsnzprintf(buffer, sizeof(buffer), format, arguments);
	printf("%s", buffer);

	if (log_file_open)
	{
		file_printf(&log_file, "%s\r\n", buffer);
	}
}

bool build_scenario_predicted_resources(void)
{
	scenario *scenario = global_scenario_get();

	if (scenario && scenario->type == _scenario_type_main_menu)
	{
		tag_iterator iterator;
		long bitmap_group_index;

		build_cache_file_printf("adding ui predicted resources...");
		tag_iterator_new(&iterator, BITMAP_GROUP_TAG);
		predicted_resources_clear(&scenario->predicted_ui_resources);

		while ((bitmap_group_index = tag_iterator_next(&iterator)) != NONE)
		{
			bitmap_group *group = (bitmap_group *)tag_get(BITMAP_GROUP_TAG, bitmap_group_index);

			for (short bitmap_index = 0; bitmap_index < group->bitmaps.count; bitmap_index++)
			{
				predicted_resources_add_resource(&scenario->predicted_ui_resources, _predicted_resource_bitmap, bitmap_group_index, bitmap_index);
			}
		}

		build_cache_file_printf("done (%d predicted resources)\n", scenario->predicted_ui_resources.count);
	}

	return true;
}

/* what only the tools need: import information, errors, documentation */
bool build_cache_file_strip_debug_geometry(void)
{
	tag_iterator iterator;
	long tag_index;
	long saved_size = 0;

	build_cache_file_printf("stripping debug geometry...");

	tag_iterator_new(&iterator, RENDER_MODEL_DEFINITION_TAG);

	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		render_model_definition *render_model = (render_model_definition *)tag_get(RENDER_MODEL_DEFINITION_TAG, tag_index);

		saved_size += tag_block_size(&render_model->import_info);
		saved_size += tag_block_size(&render_model->errors);
		tag_block_delete_all_elements(&render_model->import_info);
		tag_block_delete_all_elements(&render_model->errors);
	}

	tag_iterator_new(&iterator, COLLISION_MODEL_DEFINITION_TAG);

	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		collision_model_definition *collision_model = (collision_model_definition *)tag_get(COLLISION_MODEL_DEFINITION_TAG, tag_index);

		saved_size += tag_block_size(&collision_model->import_info);
		saved_size += tag_block_size(&collision_model->errors);
		tag_block_delete_all_elements(&collision_model->import_info);
		tag_block_delete_all_elements(&collision_model->errors);
	}

	tag_iterator_new(&iterator, PHYSICS_MODEL_DEFINITION_TAG);

	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		s_physics_model_definition *physics_model = (s_physics_model_definition *)tag_get(PHYSICS_MODEL_DEFINITION_TAG, tag_index);

		saved_size += tag_block_size(&physics_model->import_info);
		saved_size += tag_block_size(&physics_model->errors);
		tag_block_delete_all_elements(&physics_model->import_info);
		tag_block_delete_all_elements(&physics_model->errors);
	}

	tag_iterator_new(&iterator, STRUCTURE_BSP_TAG);

	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		structure_bsp *structure = (structure_bsp *)tag_get(STRUCTURE_BSP_TAG, tag_index);

		saved_size += tag_block_size(&structure->import_info);
		saved_size += tag_block_size(&structure->errors);
		tag_block_delete_all_elements(&structure->import_info);
		tag_block_delete_all_elements(&structure->errors);
	}

	tag_iterator_new(&iterator, STRUCTURE_LIGHTMAP_TAG);

	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		structure_lightmap *lightmap = (structure_lightmap *)tag_get(STRUCTURE_LIGHTMAP_TAG, tag_index);

		saved_size += tag_block_size(&lightmap->errors);
		tag_block_delete_all_elements(&lightmap->errors);
	}

	tag_iterator_new(&iterator, SOUND_EFFECT_TEMPLATE_DEFINITION_TAG);

	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		s_sound_effect_template_collection *collection = (s_sound_effect_template_collection *)tag_get(SOUND_EFFECT_TEMPLATE_DEFINITION_TAG, tag_index);

		saved_size += tag_block_size(&collection->templates);
		tag_block_delete_all_elements(&collection->templates);
		collection->input_effect_name = (string_id)NONE;
	}

	tag_iterator_new(&iterator, SHADER_DEFINITION_TAG);

	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		s_shader_definition *shader = (s_shader_definition *)tag_get(SHADER_DEFINITION_TAG, tag_index);

		saved_size += tag_block_size(&shader->parameters);
		tag_block_resize(&shader->parameters, 0);
	}

	tag_iterator_new(&iterator, SHADER_TEMPLATE_DEFINITION_TAG);

	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		s_shader_template *shader_template = (s_shader_template *)tag_get(SHADER_TEMPLATE_DEFINITION_TAG, tag_index);

		saved_size += tag_block_size(&shader_template->categories);
		saved_size += tag_block_size(&shader_template->properties);
		saved_size += tag_block_size(&shader_template->levels_of_detail);
		saved_size += shader_template->documentation.size;
		tag_block_resize(&shader_template->categories, 0);
		tag_block_resize(&shader_template->properties, 0);
		tag_block_resize(&shader_template->levels_of_detail, 0);
		tag_data_resize(&shader_template->documentation, 0);
	}

	tag_iterator_new(&iterator, SHADER_PASS_DEFINITION_TAG);

	while ((tag_index = tag_iterator_next(&iterator)) != NONE)
	{
		s_shader_pass *shader_pass = (s_shader_pass *)tag_get(SHADER_PASS_DEFINITION_TAG, tag_index);

		if (shader_pass->postprocess_definition.count > 0)
		{
			s_shader_pass_postprocess_definition_new *postprocess_definition = TAG_BLOCK_GET_ELEMENT(&shader_pass->postprocess_definition, 0, s_shader_pass_postprocess_definition_new);

			saved_size += tag_block_size(&shader_pass->parameters);
			saved_size += tag_block_size(&shader_pass->implementations);
			saved_size += shader_pass->documentation.size;
			saved_size += tag_block_size(&postprocess_definition->constants);
			saved_size += tag_block_size(&postprocess_definition->constant_info);
			tag_block_resize(&shader_pass->parameters, 0);
			tag_block_resize(&shader_pass->implementations, 0);
			tag_data_resize(&shader_pass->documentation, 0);
			tag_block_resize(&postprocess_definition->constants, 0);
			tag_block_resize(&postprocess_definition->constant_info, 0);
		}
	}

	build_cache_file_printf("saved %dkb...done\n", saved_size / 1024);

	return true;
}

/* the blocks and data that several tags of the cache file share, and what the blocks of each definition take */
void dump_block_memory(void)
{
	s_file_reference file;
	unsigned long error_code;

	create_report_file_reference(&file, "shared_tag_memory.txt");

	if (file_create(&file) && file_open(&file, FLAG(_permission_write_bit), &error_code))
	{
		file_printf(&file, "total shared block size: %.2f kB\r\n", shared_block_size / 1024.0f);

		for (std::map<tag_block_definition const *, long>::const_iterator block = shared_tag_blocks.begin(); block != shared_tag_blocks.end(); ++block)
		{
			file_printf(&file, "% 40s block: % 9d\r\n", block->first->name, block->second);
		}

		for (std::map<tag_data_definition const *, long>::const_iterator data = shared_tag_data.begin(); data != shared_tag_data.end(); ++data)
		{
			file_printf(&file, "% 40s data: % 9d\r\n", data->first->name, data->second);
		}

		file_close(&file);
	}

	create_report_file_reference(&file, "block_memory.txt");

	if (file_create(&file) && file_open(&file, FLAG(_permission_write_bit), &error_code))
	{
		file_printf(&file, "block\tcount\tsize\telement size\tactual element size\r\n");

		for (std::map<tag_block_definition const *, s_block_memory>::const_iterator block = tag_block_memory.begin(); block != tag_block_memory.end(); ++block)
		{
			s_block_memory memory = block->second;

			file_printf(&file, "%s\t%d\t%d\t%d\t%f\r\n", block->first->name, memory.count, memory.size, block->first->current_field_set->element_size, memory.size / (real)memory.count);
		}

		file_close(&file);
	}
}

/* Blocks and data with the same contents are in the cache file only once. The syntax and the strings of the scripts are written to at run time. */
static inline bool can_share_definition(unsigned long group_tag, void const *definition)
{
	return cache_file_tag_group_is_read_only(group_tag) &&
		(group_tag != SCENARIO_GROUP_TAG || (definition != &syntax_datum_block && definition != &hs_string_data_definition));
}

static bool find_shared_block(void const *block, long block_size, unsigned long virtual_base_address, unsigned long *in_out_virtual_base_address)
{
	unsigned long block_virtual_address = 0;
	bool found = false;

	if (resource_database_find(shared_block_database, block, block_size, &block_virtual_address))
	{
		shared_block_size += block_size;
		match_assert(THIS_FILE, 3663, block_virtual_address < virtual_base_address);
		*in_out_virtual_base_address = block_virtual_address;
		found = true;
	}
	else
	{
		bool added = resource_database_add(shared_block_database, block, block_size, &virtual_base_address, &block_virtual_address);

		match_assert(THIS_FILE, 3698, added || block_virtual_address==*in_out_virtual_base_address);
	}

	return found;
}

/* Writes the elements of a block, and behind them the blocks and data in them. Returns the end of what is written. */
byte *cache_file_builder_stream_tag_block(long tag_index, tag_block *block, unsigned long flags, byte *stream, byte *stream_base_address, unsigned long *in_out_virtual_base_address)
{
	unsigned long group_tag = tag_get_group_tag(tag_index);
	tag_block_definition const *definition = block->definition;
	byte *original_stream = stream;
	bool attribute_memory = TEST_BIT(flags, _cache_file_builder_stream_unknown_bit0);
	bool stream_children = !TEST_BIT(flags, _cache_file_builder_stream_without_children_bit);
	bool fixed_address = !TEST_BIT(flags, _cache_file_builder_stream_for_non_fixed_address_bit);

	match_assert(THIS_FILE, 3756, block && block->definition && block->definition->current_field_set);
	match_assert(THIS_FILE, 3757, stream && stream_base_address);
	match_assert(THIS_FILE, 3760, in_out_virtual_base_address && (TEST_BIT(flags, _cache_file_builder_stream_for_non_fixed_address_bit) || *in_out_virtual_base_address));

	if (block->definition->current_field_set->alignment_bits && !TEST_BIT(flags, _cache_file_builder_stream_for_non_fixed_address_bit))
	{
		unsigned long aligned_address = ALIGN_UP(*in_out_virtual_base_address, block->definition->current_field_set->alignment_bits);

		stream += aligned_address - *in_out_virtual_base_address;
		*in_out_virtual_base_address = aligned_address;
	}

	unsigned long virtual_base_address = *in_out_virtual_base_address;
	byte *stream_start = stream;
	long string_size = 0;
	long padding_size = 0;
	long useless_padding_size = 0;
	tag_field_scan_state state;

	tag_field_scan_state_new(&state, block->definition->current_field_set->field_ptr, NULL);
	tag_field_scan_state_add_field_type(&state, _field_pad);
	tag_field_scan_state_add_field_type(&state, _field_useless_pad);
	tag_field_scan_state_add_field_type(&state, _field_string);
	tag_field_scan_state_add_field_type(&state, _field_long_string);

	while (tag_field_scan(&state))
	{
		switch (state.field->type)
		{
		case _field_pad:
		case _field_useless_pad:
			if (attribute_memory)
			{
				padding_size += tag_field_size(state.field);

				if (state.field->type == _field_useless_pad)
				{
					useless_padding_size += tag_field_size(state.field);
				}
			}
			break;

		case _field_string:
			string_size += tag_field_size(state.field) - sizeof(string_id);
			break;

		case _field_long_string:
			string_size += 256;
			break;
		}
	}

	padding_size *= block->count;
	useless_padding_size *= block->count;
	string_size *= block->count;
	total_string_size += string_size;

	stream = ALIGN_STREAM(stream + block->definition->current_field_set->cache_file_element_size * block->count);
	long elements_size = (stream - stream_start + 3) & ~3;

	for (long element_index = 0; element_index < block->count; element_index++)
	{
		byte *destination_element = stream_start + element_index * block->definition->current_field_set->cache_file_element_size;
		long copy_size = 0;

		tag_field_scan_state_new(&state, block->definition->current_field_set->field_ptr, tag_block_get_element(block, element_index));
		tag_field_scan_state_add_all_field_types(&state);

		while (tag_field_scan(&state))
		{
			void const *source = state.address;
			void *destination = destination_element + state.field_cache_file_offset;

			switch (state.field->type)
			{
			case _field_data:
				{
					tag_data *source_data = (tag_data *)source;
					s_cache_file_tag_data *dest_data = (s_cache_file_tag_data *)destination;

					if (source_data->definition)
					{
						if (!TEST_BIT(source_data->definition->flags, 2))
						{
							if (stream_children && source_data->size > 0 && source_data->address)
							{
								bool shared = false;
								byte *data_stream = stream;
								unsigned long data_address = virtual_base_address - (unsigned long)stream_base_address + (unsigned long)stream;

								if (source_data->definition->alignment_bits)
								{
									unsigned long aligned_address = ALIGN_UP(data_address, source_data->definition->alignment_bits);

									stream += aligned_address - data_address;
									data_address = aligned_address;
								}

								if (source_data->definition->copy_data)
								{
									source_data->definition->copy_data(destination_element, source_data->address, (void const *)data_address, source_data->size, true);
								}
								else
								{
									csmemcpy(stream, source_data->address, source_data->size);
								}

								if (can_share_definition(group_tag, source_data->definition))
								{
									shared = find_shared_block(stream, source_data->size, data_address, &data_address);
								}

								if (shared)
								{
									shared_tag_data[source_data->definition] += source_data->size;
								}
								else
								{
									stream = ALIGN_STREAM(stream + source_data->size);
								}

								dest_data->address = data_address;
								dest_data->size = source_data->size;

								if (!shared && attribute_memory)
								{
									tag_memory_block *block_memory = find_tag_memory_data(tag_index, source_data->definition);

									attribute_tag_memory(tag_index, _tag_memory_tag_field, stream - data_stream);
									attribute_data_memory(block_memory, stream - data_stream);
								}
							}
							else
							{
								dest_data->size = source_data->size;
								dest_data->address = NULL;
							}

							match_assert(THIS_FILE, 3932, dest_data->address==NULL || (dword)dest_data->address>=(dword)k_tag_cache_base_address);
						}
						else
						{
							dest_data->size = 0;
							dest_data->address = NULL;
						}
					}
					else
					{
						source_data->address = NULL;
					}

					copy_size += sizeof(s_cache_file_tag_data);
				}
				break;

			case _field_block:
				{
					tag_block *source_block = (tag_block *)source;
					s_cache_file_tag_block *dest_block = (s_cache_file_tag_block *)destination;

					if (stream_children && source_block->count > 0)
					{
						unsigned long block_address = virtual_base_address - (unsigned long)stream_base_address + (unsigned long)stream;

						stream = cache_file_builder_stream_tag_block(tag_index, source_block, flags, stream, stream, &block_address);
						dest_block->address = block_address;
						dest_block->count = source_block->count;
					}
					else
					{
						dest_block->address = NULL;
						dest_block->count = source_block->count;
					}

					copy_size += sizeof(s_cache_file_tag_block);
				}
				break;

			case _field_tag_reference:
				{
					tag_reference const *source_reference = (tag_reference const *)source;
					s_cache_file_tag_reference *dest_reference = (s_cache_file_tag_reference *)destination;

					match_assert(THIS_FILE, 4001, source_reference->index==NONE || ( DATUM_INDEX_TO_ABSOLUTE_INDEX(source_reference->index)>=0 && DATUM_INDEX_TO_ABSOLUTE_INDEX(source_reference->index)<MAXIMUM_SIMULTANEOUS_TAG_INSTANCES ));

					dest_reference->group_tag = source_reference->group_tag;
					dest_reference->index = source_reference->index;
					copy_size += sizeof(s_cache_file_tag_reference);
				}
				break;

			case _field_vertex_buffer:
				{
					rasterizer_vertex_buffer *dest_vertex_buffer = (rasterizer_vertex_buffer *)destination;

					*dest_vertex_buffer = *(rasterizer_vertex_buffer const *)source;
					dest_vertex_buffer->count = 0;
					dest_vertex_buffer->hardware_format = NULL;
					dest_vertex_buffer->base_address = NULL;
					csmemset(&dest_vertex_buffer->local_d3d_vertex_buffer, 0, sizeof(dest_vertex_buffer->local_d3d_vertex_buffer));
					copy_size += sizeof(rasterizer_vertex_buffer);
				}
				break;

			default:
				{
					long cached_file_size = block->definition->current_field_set->cache_file_element_size - state.field_cache_file_offset;
					long actual_field_size = tag_field_size(state.field);
					long field_copy_size = MIN(actual_field_size, cached_file_size);

					if (state.field->type == _field_pad && state.field->id == 'alng')
					{
						match_assert(THIS_FILE, 4036, cached_file_size<=actual_field_size);
					}
					else
					{
						match_assert(THIS_FILE, 4040, field_copy_size==actual_field_size);
					}

					copy_size += field_copy_size;
					csmemcpy(destination, source, field_copy_size);
				}
				break;
			}
		}

		match_assert(THIS_FILE, 4054, copy_size==block->definition->current_field_set->cache_file_element_size);
	}

	if (fixed_address)
	{
		if (can_share_definition(group_tag, block->definition))
		{
			long block_size = stream - stream_start;
			unsigned long block_virtual_address = 0;

			if (find_shared_block(stream_start, block_size, virtual_base_address, &block_virtual_address))
			{
				shared_tag_blocks[definition] += block_size;
				match_assert(THIS_FILE, 4069, block_virtual_address < virtual_base_address);
				*in_out_virtual_base_address = block_virtual_address;

				return original_stream;
			}
		}

		if (attribute_memory)
		{
			tag_memory_block *block_memory = find_tag_memory_block(tag_index, definition);

			attribute_tag_memory(tag_index, _tag_memory_tag_field, elements_size);
			attribute_block_memory(block_memory, block->count, elements_size);
			attribute_tag_memory(tag_index, _tag_memory_padding, padding_size);
			attribute_tag_memory(tag_index, _tag_memory_infidel, useless_padding_size);
			attribute_tag_memory(tag_index, _tag_memory_tag_splat, 0);
			attribute_tag_memory(tag_index, _tag_memory_string, string_size);
			attribute_block_padding(block_memory, padding_size);

			tag_block_memory[definition].count += block->count;
			tag_block_memory[definition].size += elements_size;
		}
	}

	return stream;
}

static tag_memory_group *find_tag_memory_group(unsigned long group_tag)
{
	for (long group_index = 0; group_index < tag_memory_groups.count; group_index++)
	{
		tag_memory_group *group = tag_memory_groups.get_element(group_index);

		if (group->group_tag == group_tag)
		{
			return group;
		}
	}

	tag_memory_group *group = tag_memory_groups.get_new_element();
	group->group_tag = group_tag;

	return group;
}

static tag_memory_block *find_tag_memory_block(long tag_index, tag_block_definition const *block_definition)
{
	tag_memory_group *group = find_tag_memory_group(tag_get_group_tag(tag_index));

	match_assert(THIS_FILE, 4175, block_definition);

	for (long block_index = 0; block_index < group->blocks.count; block_index++)
	{
		tag_memory_block *block_memory = group->blocks.get_element(block_index);

		if (block_memory->block_definition == block_definition)
		{
			return block_memory;
		}
	}

	tag_memory_block *block_memory = group->blocks.get_new_element();
	block_memory->block_definition = block_definition;

	return block_memory;
}

static tag_memory_block *find_tag_memory_data(long tag_index, tag_data_definition const *data_definition)
{
	tag_memory_group *group = find_tag_memory_group(tag_get_group_tag(tag_index));

	match_assert(THIS_FILE, 4206, data_definition);

	for (long block_index = 0; block_index < group->blocks.count; block_index++)
	{
		tag_memory_block *block_memory = group->blocks.get_element(block_index);

		if (block_memory->data_definition == data_definition)
		{
			return block_memory;
		}
	}

	tag_memory_block *block_memory = group->blocks.get_new_element();
	block_memory->data_definition = data_definition;

	return block_memory;
}

static void attribute_tag_memory(long tag_index, long memory_type, long memory_size)
{
	tag_memory_instance *instance = &tag_memory_instances[DATUM_INDEX_TO_ABSOLUTE_INDEX(tag_index)];

	match_assert(THIS_FILE, 4263, DATUM_INDEX_TO_ABSOLUTE_INDEX(tag_index)>=0 && DATUM_INDEX_TO_ABSOLUTE_INDEX(tag_index)<MAXIMUM_SIMULTANEOUS_TAG_INSTANCES);
	match_assert(THIS_FILE, 4267, memory_type>=0 && memory_type<k_tag_memory_count);
	match_assert(THIS_FILE, 4268, memory_size>=0 || memory_type==_tag_memory_tag_field || memory_type==_tag_memory_total);
	match_assert(THIS_FILE, 4269, instance->memory_usage[memory_type]>=0);

	instance->memory_usage[memory_type] += memory_size;
	match_assert(THIS_FILE, 4274, instance->memory_usage[memory_type]>=0);

	if (memory_type != _tag_memory_total)
	{
		attribute_tag_memory(tag_index, _tag_memory_total, memory_size);
	}

	/* the padding is a part of the fields */
	if (memory_type == _tag_memory_padding)
	{
		attribute_tag_memory(tag_index, _tag_memory_tag_field, -memory_size);
	}
}

static void attribute_block_memory(tag_memory_block *block_memory, long element_count, long field_size)
{
	match_assert(THIS_FILE, 4296, block_memory);

	block_memory->tag_block_count++;
	block_memory->tag_block_element_count += element_count;
	block_memory->tag_block_field_size += field_size;
}

static void attribute_block_padding(tag_memory_block *block_memory, long padding_size)
{
	match_assert(THIS_FILE, 4309, block_memory);
	match_assert(THIS_FILE, 4310, block_memory->tag_block_count>0);
	match_assert(THIS_FILE, 4311, block_memory->tag_block_field_size>=padding_size);

	block_memory->tag_block_padding_size += padding_size;
	block_memory->tag_block_field_size -= padding_size;
}

static void attribute_data_memory(tag_memory_block *block_memory, long data_size)
{
	match_assert(THIS_FILE, 4323, block_memory);

	block_memory->tag_data_count++;
	block_memory->tag_data_size += data_size;
}

/* one table for each group: its blocks and data */
void dump_group_memory(void)
{
	s_file_reference file;
	unsigned long error_code;

	create_report_file_reference(&file, "group_memory.txt");

	if (file_create(&file) && file_open(&file, FLAG(_permission_write_bit), &error_code))
	{
		for (tag_group *group = tag_group_get_next(NULL); group; group = tag_group_get_next(group))
		{
			tag_memory_group *group_memory = find_tag_memory_group(group->group_tag);

			if (group_memory && group_memory->blocks.count > 0)
			{
				long total_count = 0;
				long total_element_count = 0;
				long total_size = 0;
				long total_padding_size = 0;

				file_printf(&file, "%-100s % 9s % 9s % 9s % 9s\r\n", group->name, "count", "elements", "size", "padding");

				for (long block_index = 0; block_index < group_memory->blocks.count; block_index++)
				{
					tag_memory_block *block_memory = group_memory->blocks.get_element(block_index);
					char const *name;
					long count;
					long element_count;
					long size;
					long padding_size;

					if (block_memory->block_definition)
					{
						name = block_memory->block_definition->name;
						count = block_memory->tag_block_count;
						element_count = block_memory->tag_block_element_count;
						size = block_memory->tag_block_field_size;
						padding_size = block_memory->tag_block_padding_size;
					}
					else
					{
						name = block_memory->data_definition->name;
						count = block_memory->tag_data_count;
						element_count = block_memory->tag_data_count;
						size = block_memory->tag_data_size;
						padding_size = 0;
					}

					file_printf(&file, "% 100s % 9d % 9d % 9d % 9d\r\n", name, count, element_count, size, padding_size);

					total_count += count;
					total_element_count += element_count;
					total_size += size;
					total_padding_size += padding_size;
				}

				file_printf(&file, "% 100s % 9d % 9d % 9d % 9d\r\n", "totals:", total_count, total_element_count, total_size, total_padding_size);
				file_printf(&file, "\r\n");
			}
		}

		file_close(&file);
	}
}

void build_cache_file_for_scenario(char **arguments)
{
	build_cache_file(arguments[0], 0);
}

void build_cache_file_for_scenario_and_sync(char **arguments)
{
	if (build_cache_file(arguments[0], 0))
	{
		char cache_file_path[256];
		s_xbox_sync_file file;

		cache_file_get_path(tag_name_strip_path(arguments[0]), cache_file_path, sizeof(cache_file_path));
		file.unknown0 = 0;
		file.source_path = cache_file_path;
		file.destination_path = cache_file_path;
		file.unknownc = false;
		xbox_sync_files(&file, 1, true);
	}
}

/* builds the cache file, copies it with a launch file to the xbox and starts it there */
void build_cache_file_for_scenario_and_run(char **arguments)
{
	if (build_cache_file(arguments[0], 0))
	{
		char const *map_name = tag_name_strip_path(arguments[0]);
		char cache_file_path[256];
		s_file_reference launch_file;

		cache_file_get_path(map_name, cache_file_path, sizeof(cache_file_path));

		if (file_reference_create_temporary(&launch_file))
		{
			char launch_file_path[256];

			file_reference_get_fullpath(&launch_file, launch_file_path);

			if (game_launch_file_write(map_name, 3, NULL, launch_file_path))
			{
				s_xbox_sync_file files[2];

				files[0].unknown0 = 0;
				files[0].source_path = cache_file_path;
				files[0].destination_path = cache_file_path;
				files[0].unknownc = false;
				files[1].unknown0 = 0;
				files[1].source_path = launch_file_path;
				files[1].destination_path = "launch.txt";
				files[1].unknownc = false;

				if (xbox_sync_files(files, NUMBEROF(files), true))
				{
					xbox_reboot_to_cache_build();
				}
			}

			file_delete(&launch_file);
		}
	}
}

void build_cache_file_for_scenario_language_version(char **arguments)
{
	char const *language_name = arguments[0];
	char const *scenario_name = arguments[2];
	long minor_version = atoi(arguments[1]);

	if (runtime_platform_set_language_by_name(language_name))
	{
		build_cache_file(scenario_name, minor_version);
	}
	else
	{
		error(_error_silent, "'%s' is not a supported language", language_name);
	}
}
