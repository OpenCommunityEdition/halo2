#ifndef __BLOCK_FILTER_CONTAINER_NODE_H__
#define __BLOCK_FILTER_CONTAINER_NODE_H__
#pragma once

/* ---------- headers */

#include "sapien/hierarchy_item_base.h"

/* ---------- types */

class block_field_extractor_base;
class block_node_information_factory;

/* Shows a block in containers of its own, one for each folder. Its members are not known yet: only the interface is here. */
class c_block_filter_container_node : public hierarchy_contained_item
{
public:
	c_block_filter_container_node(hierarchy_item_container *container, block_field_extractor_base *extractor, block_node_information_factory *factory);
	virtual ~c_block_filter_container_node();

	virtual new_hierarchy_item *find_node(dword const *path, long path_length);
	virtual void reset_data();
	virtual void dispose_data(CTreelistviewView &view);
	virtual HTREEITEM get_last_tree_item();

	virtual void navigate_to_folder(long folder_index);
};

#endif // __BLOCK_FILTER_CONTAINER_NODE_H__
