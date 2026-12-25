/* ---------- headers */

#include "cseries/cseries.h"
#include "animations/animation_definitions.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmaps.h"
#include "cache/cache_files.h"
#include "cache/predicted_resources.h"
#include "cseries/cseries_errors.h"
#include "items/item_definitions.h"
#include "memory/array.h"
#include "objects/object_definitions.h"
#include "scenario/scenario.h"
#include "shaders/shader_definitions.h"
#include "sound/sound_classes.h"
#include "tag_files/files.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

#include <map>
#include <stdarg.h>
#include <stdio.h>

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\cache\\cache_file_builder.cpp"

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

/* ---------- types */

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

/* ---------- prototypes */

void build_cache_file_printf(char const *format, ...);
bool build_cache_file_cull_tags(void);
bool build_simulation_definition_table(void);
bool build_object_predicted_resources(void);
bool build_shader_predicted_resources(void);
bool build_scenario_predicted_resources(void);
static tag_memory_group *find_tag_memory_group(unsigned long group_tag);
void dump_tag_memory(tag_memory_instance *instances);
void dump_sound_memory(void);
void dump_scenario_tags(void);
void dump_group_memory(void);
void dump_block_memory(void);

void predicted_resources_clear(tag_block *predicted_resources);
void predicted_resources_add_resource(tag_block *predicted_resources, short type, long tag_index, short resource_index);
void predicted_resources_add_resources_from_model_tag(tag_block *predicted_resources, long model_index, bool add_geometry, bool add_bitmaps);
void predicted_resources_add_resources_from_shader_tag(tag_block *predicted_resources, long shader_index);

/* ---------- globals */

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

array_template<tag_memory_group> tag_memory_groups;

static long sound_class_sizes[NUMBER_OF_SOUND_CLASSES];
static long sound_class_permutation_counts[NUMBER_OF_SOUND_CLASSES];
static long shared_block_size;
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
	vprintf(format, arguments);
	va_end(arguments);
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
