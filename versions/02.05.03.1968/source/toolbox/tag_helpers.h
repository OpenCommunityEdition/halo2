#ifndef __TAG_HELPERS_H__
#define __TAG_HELPERS_H__
#pragma once

/* ---------- headers */

#include "memory/array.h"
#include "tag_files/tag_field_scan.h"

/* ---------- forward declarations */

struct tag_block_definition;

/* ---------- classes */

/* Goes over the fields of one element of a block, without the blocks below it. */
class c_tag_field_scanner
{
public:
	c_tag_field_scanner(tag_field const *fields, void const *address);

	void set_scan_flags(unsigned long flags);
	void add_scan_type(short type);
	void add_all_scan_types(void);

	bool next(void);

	tag_field const *field(void) const;
	void const *address(void) const;
	char const *name(void) const;
	void const *definition(void) const;
	short type(void) const;
	unsigned long id(void) const;

private:
	tag_field_scan_state m_state;
};

/* Finds the blocks that contain fields of some types, themselves or in the blocks below them. */
class recursive_field_finder
{
public:
	recursive_field_finder(array_template<tag_block_definition const *> *blocks, unsigned long const *field_types) :
		blocks(blocks),
		field_types(field_types)
	{
	}

	void find(tag_field const *fields);

private:
	bool find_recursive(tag_field const *fields, tag_block_definition const *definition);

	array_template<tag_block_definition const *> *blocks;
	unsigned long const *field_types;
};

/* Goes over the fields of a tag with all its blocks. */
class recursive_field_iterator
{
public:
	recursive_field_iterator(long tag_index);

	void add_scan_type(short type);
	bool next(void);
	tag_field_scan_state &get(void);

private:
	void initialize(tag_field *fields, void *address);

	array_template<tag_block_definition const *> blocks;
	array_template<tag_field_scan_state> scan_state_stack;
	array_template<long> block_indices;
	array_template<short> scan_types;
	bool blocks_found;
	long top;
};

#endif // __TAG_HELPERS_H__
