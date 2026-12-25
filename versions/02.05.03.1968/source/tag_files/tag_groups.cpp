/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include "cache/cache_files_windows.h"
#include "cseries/async.h"
#include <ctype.h>
#include "tag_files/string_ids.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\tag_files\\tag_groups.cpp"

enum
{
	k_string_id_length = 128,
	k_maximum_string_ids = 4096,
	k_maximum_string_id_storage = 131072
};

/* ---------- prototypes */

static char const *tag_block_get_name(tag_block const *block);
static void string_id_read_from_cache_file(unsigned long index, char *string);
static char const *string_id_get_from_cache_file(unsigned long index);

/* ---------- globals */

unsigned long k_string_id_length_shift = 24;
unsigned long k_string_id_index_mask = 0x00FFFFFF;

static char g_string_id_storage[k_maximum_string_id_storage];
static long g_string_id_index_buffer[k_maximum_string_ids];
static long g_string_id_count;
static long g_string_id_buffers_offset;

/* ---------- code */

void tag_load_missing_tags_reset(void)
{
}

void tag_load_missing_tags_report(void)
{
}

void *tag_data_get_pointer(tag_data const *data, long offset, long size)
{
	match_assert(THIS_FILE, 4807, size>=0);
	match_assert(THIS_FILE, 4808, offset>=0 && offset+size<=data->size);

	return (byte *)data->address + offset;
}

void *tag_block_get_element_with_size(tag_block const *block, long index, long element_size)
{
	match_assert(THIS_FILE, 4911, block);
	match_assert(THIS_FILE, 4912, block->count>=0);
	match_assert(THIS_FILE, 4917, !block->definition);

	if (index < 0 || index >= block->count)
	{
		match_vwarn(THIS_FILE, 4931, false,
			csprintf(temporary, "#%d is not a valid %s index in [#0, #%d)",
				index, tag_block_get_name(block), block->count));
	}

	match_assert(THIS_FILE, 4960, block->address);

	return (byte *)block->address + index * element_size;
}

static char const *tag_block_get_name(tag_block const *block)
{
	char const *block_name = "";

	block_name = "<unknown>";

	return block_name;
}

void *tag_block_get_range_with_size(tag_block const *block, long index, long count, long element_size)
{
	void *address = tag_block_get_element_with_size(block, index, element_size);

	if (count > 1 && index + count > block->count)
	{
		match_vwarn(THIS_FILE, 4986, false,
			csprintf(temporary, "[#%d, #%d) is not a valid %s range in [#0, #%d)",
				index, index + count, tag_block_get_name(block), block->count));
	}

	return address;
}

void string_id_convert_string(char *string)
{
	for (char *character = string; *character; character++)
	{
		*character = tolower(*character);

		if (*character == ' ' || *character == '-')
		{
			*character = '_';
		}
	}
}

void string_id_load_strings(cache_file_header *header)
{
	long offset;
	long read_count;
	bool completion_flag;

	g_string_id_buffers_offset = header->string_id_buffers_offset;
	g_string_id_count = header->string_id_count;

	offset = header->string_id_index_offset;
	read_count = cache_file_round_up_read_size(header->string_id_count * sizeof(long));
	match_assert(THIS_FILE, 5570, read_count < sizeof(g_string_id_index_buffer));
	cache_file_read(NONE, offset, read_count, g_string_id_index_buffer, &completion_flag, _async_priority_blocking_generic);
	async_yield_until_done(&completion_flag, false);

	offset = header->string_id_data_offset;
	read_count = cache_file_round_up_read_size(header->string_id_data_count);
	match_assert(THIS_FILE, 5586, read_count < sizeof(g_string_id_storage));
	cache_file_read(NONE, offset, read_count, g_string_id_storage, &completion_flag, _async_priority_blocking_generic);
	async_yield_until_done(&completion_flag, false);
}

string_id string_id_exists(char const *string)
{
	string_id id = _string_id_invalid;
	long count = g_string_id_count;
	long index;
	char local_string[k_string_id_length];
	char cache_file_string[k_string_id_length];

	strcpy(local_string, string);
	string_id_convert_string(local_string);

	for (index = 0; index < count; index++)
	{
		string_id_read_from_cache_file(index, cache_file_string);
		if (strcmp(local_string, cache_file_string) == 0)
		{
			id = (string_id)((strlen(local_string) << k_string_id_length_shift) | index);
			break;
		}
	}

	return id;
}

static void string_id_read_from_cache_file(unsigned long index, char *string)
{
	long storage_index;

	match_assert(THIS_FILE, 5634, index >= 0);
	match_assert(THIS_FILE, 5635, index < g_string_id_count);

	storage_index = g_string_id_index_buffer[index];
	match_assert(THIS_FILE, 5641, (storage_index >= 0)&& (storage_index < k_maximum_string_id_storage));
	strcpy(string, &g_string_id_storage[storage_index]);
}

char *string_id_get_string(string_id id, char *text)
{
	unsigned long index = id & k_string_id_index_mask;

	csmemset(text, 0, k_string_id_length);
	match_vwarn(THIS_FILE, 5713, index < g_string_id_count, "string id out of range");
	if (index < g_string_id_count)
	{
		string_id_read_from_cache_file(index, text);
	}

	return text;
}

char const *string_id_get_string_const(string_id id)
{
	unsigned long index = id & k_string_id_index_mask;
	char const *text = NULL;

	if (index >= 0 && index < g_string_id_count)
	{
		text = string_id_get_from_cache_file(index);
	}

	return text;
}

static char const *string_id_get_from_cache_file(unsigned long index)
{
	long storage_index;
	char const *text;

	match_assert(THIS_FILE, 5608, index >= 0);
	match_assert(THIS_FILE, 5609, index < g_string_id_count);

	storage_index = g_string_id_index_buffer[index];
	match_assert(THIS_FILE, 5615, (storage_index >= 0)&& (storage_index < k_maximum_string_id_storage));
	text = &g_string_id_storage[storage_index];

	return text;
}

bool c_old_string_id::is_string(char const *string) const
{
	char local_string[sizeof(m_string)];
	char id_string[sizeof(m_string)];
	bool result;

	strncpy(local_string, string, sizeof(local_string));
	local_string[sizeof(local_string) - 1] = '\0';
	string_id_convert_string(local_string);

	strcpy(id_string, m_string);
	string_id_convert_string(id_string);

	result = strcmp(local_string, id_string) == 0;

	return result;
}
