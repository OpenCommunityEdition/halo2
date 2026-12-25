#ifndef __LRUV_CACHE_H__
#define __LRUV_CACHE_H__
#pragma once

/* ---------- constants */

enum e_hole_algorithm
{
	_lruv_hole_algorithm_age = 0,
	_lruv_hole_algorithm_fragmentation,
	_lruv_hole_algorithm_blend,
	k_number_of_lruv_hole_algorithms
};

enum
{
	_lruv_cache_page_usage_allocated_bit = 0,
	_lruv_cache_page_usage_used_this_frame_bit,
	_lruv_cache_page_usage_old_bit,
	_lruv_cache_page_usage_locked_bit,
	k_lruv_cache_page_usage_flags_built_in_count,

	_lruv_cache_page_custom1_bit = k_lruv_cache_page_usage_flags_built_in_count,
	_lruv_cache_page_custom2_bit,
	_lruv_cache_page_custom3_bit,
	_lruv_cache_page_custom4_bit,
	k_lruv_cache_page_usage_flags_count
};

/* ---------- macros */

#ifndef DEBUG
// Release versions leave out where the allocation was made, in the calls as in the function itself.
#define lruv_new(name, page_count, page_size_bits, maximum_block_count, delete_block, locked_block, usage, file, line, allocation) lruv_new(name, page_count, page_size_bits, maximum_block_count, delete_block, locked_block, usage, allocation)
#define lruv_delete(cache, file, line) lruv_delete(cache)
#endif

/* Compiled out, but every cache still goes through them after lruv_new and around lruv_delete. */
#define lruv_debug_register(cache) do {} while (0)
#define lruv_debug_unregister(cache) do {} while (0)

/* ---------- types */

class c_allocation_base;
class c_persist_stream;
union real_rgb_color;
struct _iobuf;
struct s_data_array;
struct lruv_cache;

typedef void (*lruv_delete_block_proc)(long block_index);
typedef bool (*lruv_locked_block_proc)(long block_index);
typedef unsigned char (*lruv_usage_block_proc)(long block_index);
typedef void (*lruv_header_proc)(_iobuf *file);
typedef char const *(*lruv_name_block_proc)(char *buffer, long buffer_size, long block_index);
typedef real_rgb_color const *(*lruv_page_usage_color_proc)(long row, unsigned char page_usage);
typedef void (*lruv_page_list_get_string_proc)(char *buffer, long buffer_size, long block_index);

/* ---------- prototypes */

lruv_cache *lruv_new(char const *, long, long, long, void (*)(long), bool (*)(long), unsigned char (*)(long));
long lruv_allocation_size(long maximum_block_count);
void lruv_initialize(lruv_cache *, char const *, long, long, long, void (*)(long), bool (*)(long), unsigned char (*)(long));
void lruv_update_function_pointers(lruv_cache *cache, void (*delete_block_proc)(long), bool (*locked_block_proc)(long));
void lruv_delete(lruv_cache *cache);
void lruv_idle(lruv_cache *cache);
void lruv_flush(lruv_cache *cache);
long lruv_block_new(lruv_cache *cache, long size, long minimum_age);
void lruv_block_delete(lruv_cache *cache, long block_index);
void lruv_block_touch(lruv_cache *cache, long block_index);
long lruv_block_get_age(lruv_cache *cache, long block_index);
unsigned long lruv_block_get_address(lruv_cache *cache, long block_index);
bool lruv_block_touched(lruv_cache *cache, long block_index);
void lruv_cache_get_page_usage(lruv_cache *cache, unsigned char *page_usage);
void lruv_resize(lruv_cache *cache, long new_page_count);
long lruv_get_page_count(lruv_cache *cache);
bool lruv_has_locked_proc(lruv_cache const *cache);
void lruv_debug_to_file(char const *path, char const *failed_allocation_name, long failed_allocation_size, lruv_cache *cache, void (*header_proc)(_iobuf *), char const * (*name_block_proc)(char *, long));

/* ---------- globals */

extern bool lruv_lirp_enabled;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct lruv_cache;

lruv_cache *lruv_new_with_allocator(void * (*)(char const *, char const *, long), char const *, long, long, long, void (*)(long), bool (*)(long), unsigned char (*)(long));

#endif // __LRUV_CACHE_H__
