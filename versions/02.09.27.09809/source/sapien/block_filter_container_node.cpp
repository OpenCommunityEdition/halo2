/* ---------- headers */

#include "stdafx.h"
#include "sapien/block_filter_container_node.h"
#include "sapien/block_hierarchy_filter_container.h"
#include "sapien/block_node_information_factory.h"
#include "sapien/tag_block_interface.h"
#include "tag_files/tag_group_editing.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE ".\\block_filter_container_node.cpp"

enum
{
	FOLDER_NODE_PATH_TAG= 'filt',

	/* the field's definition is a c_folder_filter */
	CUSTOM_FOLDER_FILTER_TAG= 'cflt',

	/* the field holds the index of a folder of the editor */
	EDITOR_FOLDER_TAG= 'ugly'
};

/* ---------- types */

/* Makes folders for a field that is no enumeration and no block index. The names are guesses. */
class __declspec(novtable) c_folder_filter
{
public:
	virtual long get_folder_count() = 0;
	virtual long get_folder(long folder_index) = 0;
};

/* ---------- prototypes */

/* The folders of the editor (editor_folders.cpp); the names are guesses. */
void editor_folders_update(long tag_offset, tag_block_interface *block);
long editor_folders_get_count(long tag_offset);
long editor_folders_get_folder(long tag_offset, long index);

/* ---------- globals */

extern tag_block_definition g_scenario_editor_folder_block;

/* ---------- code */

dword *c_block_filter_container_node::save_node_path(dword *path, long path_length)
{
	dword *path_end = save_node_path_internal(path, path_length, container);

	if (path_end && path_length - (path_end - path) > 0)
	{
		*path_end++ = FOLDER_NODE_PATH_TAG;
	}

	return path_end;
}

static long get_filter_folder_count(block_field_extractor_base *block_extractor, s_field_filter const &block_filter)
{
	if (block_filter.field->id == CUSTOM_FOLDER_FILTER_TAG)
	{
		c_folder_filter *folder_filter = (c_folder_filter *)block_filter.field->definition;

		match_assert(THIS_FILE, 114, folder_filter);

		return folder_filter->get_folder_count();
	}

	if (block_filter.field->definition == &g_scenario_editor_folder_block)
	{
		tag_block_interface *block = block_extractor->get_tag_block();

		editor_folders_update((long)block_extractor->get_tag_offset(), block);

		return editor_folders_get_count((long)block_extractor->get_tag_offset());
	}

	switch (tag_field_get_value_type(block_filter.field))
	{
	case _tag_field_value_block_index:
		{
			tag_block_interface *block = block_extractor->resolve_block_reference((tag_block_definition const *)block_filter.field->definition);

			if (block)
			{
				return block->count();
			}
		}
		break;
	case _tag_field_value_flags:
		return *(short const *)block_filter.field->definition;
	case _tag_field_value_enum:
		return *(short const *)block_filter.field->definition;
	}

	return 0;
}

static long get_filter_folder(block_field_extractor_base *block_extractor, s_field_filter const &block_filter, long folder_index)
{
	match_assert(THIS_FILE, 168, folder_index<get_filter_folder_count(block_extractor, block_filter));
	match_assert(THIS_FILE, 169, folder_index>=0);

	if (block_filter.field->id == CUSTOM_FOLDER_FILTER_TAG)
	{
		c_folder_filter *folder_filter = (c_folder_filter *)block_filter.field->definition;

		match_assert(THIS_FILE, 174, folder_filter);

		return folder_filter->get_folder(folder_index);
	}

	if (block_filter.field->definition == &g_scenario_editor_folder_block)
	{
		return editor_folders_get_folder((long)block_extractor->get_tag_offset(), folder_index);
	}

	return folder_index;
}

new_hierarchy_item *c_block_filter_container_node::find_node(dword const *path, long path_length)
{
	new_hierarchy_item *node = NULL;

	if (path_length > 1 && path[0] == FOLDER_NODE_PATH_TAG)
	{
		long folder_count = m_folders.size();

		for (long folder_index = 0; folder_index < folder_count && !node; folder_index++)
		{
			node = m_folders.element(folder_index).container->find_node(path + 1, path_length - 1);
		}
	}

	return node;
}

void c_block_filter_container_node::dispose_data(CTreelistviewView &view)
{
	reset_data();

	long folder_count = m_folders.size();

	for (long folder_index = 0; folder_index < folder_count; folder_index++)
	{
		m_folders.element(folder_index).container->dispose_data(view);
	}
}

/* Selects the node of one of the editor's folders. */
void c_block_filter_container_node::navigate_to_folder(long folder_index)
{
	long folder_count = m_folders.size();

	for (long index = 0; index < folder_count; index++)
	{
		s_folder const &folder = m_folders.element(index);

		if (folder.field->id == EDITOR_FOLDER_TAG && folder.filter_value == folder_index)
		{
			WTL::CTreeItem &tree_item = folder.container->tree_item;

			folder.container->tree_item.GetTreeView()->PostMessage(TVM_SELECTITEM, TVGN_CARET, (LPARAM)(HTREEITEM)folder.container->tree_item);
			break;
		}
	}
}

HTREEITEM c_block_filter_container_node::get_last_tree_item()
{
	return m_folders.size() ? (HTREEITEM)m_folders.end()[-1].container->tree_item : NULL;
}

c_block_filter_container_node::c_block_filter_container_node(hierarchy_item_container *container, block_field_extractor_base *extractor, block_node_information_factory *factory) :
	hierarchy_contained_item(container),
	m_factory(factory),
	m_extractor(extractor)
{
	m_extractor->get_folder_filters(&m_filters);
	m_first_folder_indices.resize_fill(m_filters.size(), NONE);
	m_folder_counts.resize_fill(m_filters.size(), 0);
}

c_block_filter_container_node::~c_block_filter_container_node()
{
	long folder_count = m_folders.size();

	for (long folder_index = 0; folder_index < folder_count; folder_index++)
	{
		delete m_folders.element(folder_index).container;
		m_folders.element(folder_index).container = NULL;
	}
}

/* Makes and removes folders until each filter has as many as it needs. */
void c_block_filter_container_node::update_folders()
{
	HTREEITEM insert_after = container->get_insert_after(this);
	long index_change = 0;
	long old_folder_count = m_folders.size();
	long filter_count = m_filters.size();

	for (long filter_index = 0; filter_index < filter_count; filter_index++)
	{
		s_field_filter const &filter = m_filters.element(filter_index);

		if (m_first_folder_indices.element(filter_index) != NONE)
		{
			m_first_folder_indices.element(filter_index) += index_change;
		}

		long first_folder_index = m_first_folder_indices.element(filter_index);
		long old_count = m_folder_counts.element(filter_index);
		long new_count = get_filter_folder_count(m_extractor, filter);
		long index;

		if (first_folder_index != NONE)
		{
			long common_count = MIN(old_count, new_count);

			for (index = 0; index < common_count; index++)
			{
				m_folders.element(first_folder_index + index).filter_value = get_filter_folder(m_extractor, filter, index);
				insert_after = m_folders.element(first_folder_index + index).container->tree_item;
			}
		}

		for (index = old_count; index < new_count; index++)
		{
			if (first_folder_index == NONE)
			{
				first_folder_index = m_folders.size();
			}

			long filter_value = get_filter_folder(m_extractor, filter, index);
			long folder_index = first_folder_index + index;

			if (!dynamic_array_insert_element((dynamic_array *)&m_folders, folder_index))
			{
				m_folders.throw_out_of_memory();
			}

			s_folder &folder = m_folders.element(folder_index);

			folder.field = filter.field;
			folder.filter_value = NONE;
			folder.container = m_factory->create_and_populate_filter_hierarchy(container->tree_item, insert_after, this, container->node_info.get(), filter, filter_value);
			folder.filter_value = filter_value;
			insert_after = m_folders.element(folder_index).container->tree_item;
			index_change++;
		}

		for (index = old_count - 1; index >= new_count; index--)
		{
			long folder_index = first_folder_index + index;

			m_folders.element(folder_index).filter_value = NONE;
			delete m_folders.element(folder_index).container;
			dynamic_array_delete_element((dynamic_array *)&m_folders, folder_index);
			index_change--;
		}

		m_first_folder_indices.element(filter_index) = new_count ? first_folder_index : NONE;
		m_folder_counts.element(filter_index) = new_count;
	}

	container->add_child_count(m_folders.size() - old_folder_count);
}

void c_block_filter_container_node::reset_data()
{
	update_folders();

	long folder_count = m_folders.size();

	for (long folder_index = 0; folder_index < folder_count; folder_index++)
	{
		m_folders.element(folder_index).container->set_filter_value(m_folders.element(folder_index).filter_value);
	}
}
