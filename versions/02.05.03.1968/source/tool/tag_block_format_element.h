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
public:
	static char *format(tag_block const *block, long element_index, char *string, long string_size);

private:
	static block_name_field_data const &get_name_field(tag_block_definition const *definition);

	static std::map<tag_block_definition const *, block_name_field_data> block_name_map;
};

/* ---------- prototypes */

char *tag_block_format_element(tag_block const *block, long element_index, char *string, long string_size);

#endif // __TAG_BLOCK_FORMAT_ELEMENT_H__
