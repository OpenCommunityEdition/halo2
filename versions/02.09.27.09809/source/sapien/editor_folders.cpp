/* ---------- headers */

#include "stdafx.h"
#include "sapien/block_field_extractor.h"
#include "sapien/tag_block_interface.h"
#include "tag_files/tag_groups.h"
#include "toolbox/tag_helpers.h"

#include <deque>
#include <map>
#include <set>

/* ---------- constants */

#define THIS_FILE ".\\editor_folders.cpp"

/* ---------- types */

/* The field of a block that holds the index of the folder of an element. The names are guesses. */
struct s_editor_folder_field
{
	tag_field const *field;
	long offset;
};

typedef std::map<tag_block_definition const *, s_editor_folder_field> editor_folder_field_map;
typedef std::map<__int64, std::deque<long> > editor_folder_map;

/* ---------- prototypes */

void editor_folders_initialize(void);
void editor_folders_dispose(void);
void editor_folders_initialize_for_new_map(void);
void editor_folders_dispose_from_old_map(void);
void editor_folders_update(long tag_offset, tag_block_interface *block);

/* ---------- globals */

extern tag_block_definition g_scenario_editor_folder_block;

static editor_folder_field_map g_editor_folder_fields;

/* the folders that the elements of a block use */
static editor_folder_map g_editor_folders;

/* ---------- code */

void editor_folders_initialize(void)
{
}

void editor_folders_dispose(void)
{
	g_editor_folder_fields.clear();
}

void editor_folders_initialize_for_new_map(void)
{
}

void editor_folders_dispose_from_old_map(void)
{
	g_editor_folders.clear();
}

void editor_folders_update(long tag_offset, tag_block_interface *block)
{
	tag_block_definition const *definition = block->get_definition();
	editor_folder_field_map::iterator folder_field = g_editor_folder_fields.find(definition);

	if (folder_field == g_editor_folder_fields.end())
	{
		c_tag_field_scanner scanner(block->get_definition()->current_field_set->field_ptr, NULL);

		scanner.add_scan_type(_field_char_block_index);
		scanner.add_scan_type(_field_short_block_index);
		scanner.add_scan_type(_field_long_block_index);

		do
		{
			if (!scanner.next())
			{
				return;
			}
		}
		while (scanner.definition() != &g_scenario_editor_folder_block);

		s_editor_folder_field new_field;

		new_field.field = scanner.field();
		new_field.offset = scanner.offset();
		folder_field = g_editor_folder_fields.insert(editor_folder_field_map::value_type(definition, new_field)).first;
	}

	if (g_editor_folders.find(tag_offset) == g_editor_folders.end())
	{
		tag_block_interface *folder_interface = block->resolve_block_reference(&g_scenario_editor_folder_block);

		match_assert(THIS_FILE, 95, folder_interface);

		long folder_count = folder_interface->count();
		s_editor_folder_field const &field = folder_field->second;
		std::set<long> used_folders;
		long count = block->count();

		for (long i = 0; i < count; i++)
		{
			long folder_index = tag_field_get_block_index(field.field, (byte *)block->get_element(i) + field.offset);

			if (folder_index == PIN(folder_index, 0, folder_count - 1))
			{
				used_folders.insert(folder_index);
			}
		}

		g_editor_folders[tag_offset].assign(used_folders.begin(), used_folders.end());
	}
}
