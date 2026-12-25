#ifndef __CACHE_FILES_H__
#define __CACHE_FILES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/async.h"
#include "memory/data.h"
#include "memory/static_arrays.h"
#include "scenario/scenario.h"
#include "tag_files/files.h"

/* ---------- constants */

enum
{
	k_cache_file_header_signature = 'head',
	k_cache_file_footer_signature = 'foot',
	k_cache_file_tags_header_signature = 'tags',
	k_cache_file_version = 8
};

enum e_shared_resource_database_type
{
	_shared_resource_database_type_none = NONE,
	_shared_resource_database_type_first = 0,
	_shared_resource_database_type_ui = _shared_resource_database_type_first,
	_shared_resource_database_type_multiplayer,
	_shared_resource_database_type_single_player,
	k_shared_resource_database_type_count
};

enum e_cache_file_progress_type
{
	_cache_file_progress_completed = 0,
	_cache_file_megabytes_remaining
};

/* ---------- macros */

#ifndef DEBUG
#define tag_get(group_tag, tag_index) (::global_tag_instances[DATUM_INDEX_TO_ABSOLUTE_INDEX(tag_index)].base_address)
#endif

/* ---------- forward declarations */

struct s_tag_instance_datum;
struct scenario_structure_bsp_reference;

/* ---------- types */

struct cache_file_header
{
	long header_signature;
	long version;
	long size;
	long compressed_file_padding;
	long tags_offset;
	long tags_header_size;
	long tag_data_size;
	long total_tags_size;
	c_static_string<256> path;
	c_static_string<32> build_number;
	short scenario_type;
	unsigned long checksum;
	byte unknown148[4];
	file_last_modification_date slot_modification_date;
	long low_detail_texture_number;
	long low_detail_texture_offset;
	long low_detail_texture_byte_count;
	long string_id_buffers_offset;
	long string_id_count;
	long string_id_data_count;
	long string_id_index_offset;
	long string_id_data_offset;
	c_static_array<bool, k_shared_resource_database_type_count> shared_map_usage;
	byte pad177[1];
	file_last_modification_date creation_date;
	file_last_modification_date shared_creation_dates[k_shared_resource_database_type_count];
	c_static_string<32> name;
	e_language language;
	c_static_string<256> tag_path;
	long minor_version_number;
	long debug_tag_name_count;
	long debug_tag_name_data_offset;
	long debug_tag_name_data_size;
	long debug_tag_name_index_offset;
	unsigned long realtime_checksum;
	byte unused[0x528];
	long footer_signature;
};

struct s_cache_file_tag_group
{
	unsigned long group_tag;
	unsigned long parent_group_tags[2];
};

struct cache_file_tag_instance
{
	unsigned long group_tag;
	long tag_index;
	void *base_address;
	long size;
};

struct cache_file_tags_header
{
	s_cache_file_tag_group *tag_groups;
	long tag_group_count;
	cache_file_tag_instance *tag_instances;
	long scenario_tag_index;
	long game_globals_tag_index;
	unsigned long tags_checksum;
	long tag_count;
	unsigned long signature;
};

struct tag_iterator
{
	union
	{
		/* What the users of the iterator ask for its index. */
		c_data_iterator<s_tag_instance_datum> data_iterator;

		struct
		{
			void *datum;
			s_data_iterator iterator;
		};
	};

	unsigned long key_group_tag;
};

inline ENUM_POSTFIX_INCREMENT(e_shared_resource_database_type)

/* ---------- prototypes */

char const *cache_files_map_directory(void);
void cache_file_get_path(char const *, char *);
bool cache_file_header_verify(cache_file_header *header, char const *name, bool fatal);
cache_file_header const *cache_files_get_header(void);
bool scenario_tags_load(char const *name);
void scenario_tags_unload(void);
bool scenario_structure_bsp_load(scenario_structure_bsp_reference *reference);
void scenario_structure_bsp_unload(scenario_structure_bsp_reference *reference);
void tag_files_open(void);
void tag_files_close(void);
unsigned long tag_get_group_tag(long tag_index);
unsigned long tag_groups_checksum(void);
unsigned long cache_files_get_checksum(void);
long tag_loaded(unsigned long group_tag, char const *name);
void cache_files_enable_writes(void);
void cache_files_disable_writes(void);
void tag_iterator_new(tag_iterator *iterator, unsigned long key_group_tag);
long tag_iterator_next(tag_iterator *iterator);
long cache_file_read(long tag_index, long offset, long size, void *buffer, bool *completion_flag_reference, async_priority blocking);
char const *tag_get_name(long tag_index);

#ifdef DEBUG
void *tag_get(unsigned long expected_group_tag, long tag_index);
#endif

/* ---------- globals */

extern char const *k_multiplayer_shared_scenario_tag;
extern char const *k_single_player_shared_scenario_tag;
extern char const *k_main_menu_scenario_tag;
extern char const *k_introduction_scenario_tag;
extern char const *k_cache_file_extension;
extern cache_file_tag_instance *global_tag_instances;

#endif // __CACHE_FILES_H__
