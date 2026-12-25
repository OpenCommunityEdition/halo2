#ifndef __TAG_BLOCK_FORMAT_ELEMENT_H__
#define __TAG_BLOCK_FORMAT_ELEMENT_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/tag_groups.h"

#include <map>

/* ---------- types */

/* where the elements of a block keep their name */
struct block_name_field_data
{
	tag_field const *field;
	long offset;
};

/* ---------- classes */

class block_element_formatter
{
private:
	static std::map<tag_block_definition const *, block_name_field_data> block_name_map;
};

#endif // __TAG_BLOCK_FORMAT_ELEMENT_H__
