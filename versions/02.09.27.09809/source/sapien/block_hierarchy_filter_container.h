#ifndef __BLOCK_HIERARCHY_FILTER_CONTAINER_H__
#define __BLOCK_HIERARCHY_FILTER_CONTAINER_H__
#pragma once

/* ---------- headers */

#include "sapien/hierarchy_item_container.h"

/* ---------- types */

/* The container of one folder of a block. It has one more virtual function at the end, whose name and purpose are not known. */
class c_block_hierarchy_filter_container : public hierarchy_item_container
{
public:
	c_block_hierarchy_filter_container(WTL::CTreeItem const &parent_item, HTREEITEM insert_after, hierarchy_item_base *parent, node_information_facade *parent_facade, node_information_factory *factory, unsigned long flags);

	virtual new_hierarchy_item *find_node(dword const *path, long path_length);
	virtual dword *save_node_path(dword *path, long path_length);

	virtual void get_node_name(char *name, long maximum_length);
};

#endif // __BLOCK_HIERARCHY_FILTER_CONTAINER_H__
