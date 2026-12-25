/* ---------- headers */

#include "stdafx.h"
#include "cseries/cseries.h"
#include "guerilla/tag_information.h"

/* ---------- code */

field_information::field_information(block_information *parent_field, tag_field const *field, long offset, long size, void *address, tag_information *tag_info) :
	dialog(NULL),
	field(field),
	address(address),
	tag_info(tag_info),
	next_field(NULL),
	parent_field(parent_field),
	offset(offset),
	size(size)
{
}

tag_block *block_information::get_block()
{
	return (tag_block *)address;
}

long block_information::get_element()
{
	return element_index;
}

unsigned long tag_information::get_group_tag() const
{
	return group_tag;
}

field_information *tag_information::get_first_field()
{
	return fields;
}
