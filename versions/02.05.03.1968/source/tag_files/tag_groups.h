#ifndef __TAG_GROUPS_H__
#define __TAG_GROUPS_H__
#pragma once

/* ---------- macros */

#ifndef DEBUG
#define tag_block_get_range_with_size(block, index, count, element_size) tag_block_get_element_with_size(block, index, element_size)
#endif

#ifdef DEBUG
#define TAG_BLOCK_GET_ELEMENT(block, index, type) \
	((type *)tag_block_get_element_with_size(block, index, sizeof(type)))
#else
#define TAG_BLOCK_GET_ELEMENT(block, index, type) \
	(&((type *)(block)->address)[index])
#endif

#ifdef DEBUG
#else
#endif

#ifdef DEBUG
#define TAG_DATA_GET_POINTER(data, offset, size, type) \
	((type *)tag_data_get_pointer(data, offset, size))
#else
#define TAG_DATA_GET_POINTER(data, offset, size, type) \
	((type *)((byte *)(data)->address + (offset)))
#endif

/* ---------- forward declarations */

enum string_id;
struct cache_file_header;
struct tag_block_definition;
struct tag_data_definition;

/* ---------- types */

struct tag_block_definition;
struct tag_data_definition;

struct tag_block
{
	long count;
	void *address;
	tag_block_definition *definition;
};

struct tag_data
{
	long size;
	unsigned long flags;
	long stream_position;
	void *address;
	tag_data_definition *definition;
};

struct tag_reference
{
	unsigned long group_tag;
	char *name;
	long name_length;
	long index;
};

class c_old_string_id
{
public:
	bool is_string(char const *string) const;

	char const *get_string() const
	{
		return m_string;
	}

	char m_string[28];
	string_id m_id;
};

/* ---------- prototypes */

void tag_load_missing_tags_reset(void);
void tag_load_missing_tags_report(void);
void *tag_data_get_pointer(tag_data const *data, long offset, long size);
void string_id_convert_string(char *string);
void string_id_load_strings(cache_file_header *header);
string_id string_id_exists(char const *string);
char *string_id_get_string(string_id id, char *text);
char const *string_id_get_string_const(string_id id);

void *tag_block_get_element_with_size(tag_block const *block, long index, long element_size);

#ifdef DEBUG
void *tag_block_get_range_with_size(tag_block const *block, long index, long count, long element_size);
#endif

#ifdef TAG_BUILD
bool tag_data_resize(tag_data *data, long new_size);
bool tag_block_resize(tag_block *block, long new_count);
long tag_block_add_element(tag_block *block);
void tag_block_delete_element(tag_block *block, long index);
bool duplicate_recursive_tag_block(tag_block const *source, long source_index, tag_block *destination, long destination_index);
bool duplicate_recursive_tag_block_elements(tag_block const *source, tag_block *destination);
#endif

/* ---------- globals */

extern unsigned long k_string_id_length_shift;
extern unsigned long k_string_id_index_mask;

#endif // __TAG_GROUPS_H__
