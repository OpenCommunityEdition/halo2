#ifndef __TEXTURE_CACHE_H__
#define __TEXTURE_CACHE_H__
#pragma once

/* ---------- headers */

#include "bitmaps/bitmaps.h"
#include "cseries/allocation.h"
#include "cseries/async.h"

/* ---------- constants */

enum e_texture_cache_allocation
{
	_texture_cache_allocation_fast = 0,
	_texture_cache_allocation_more_reliable,
	_texture_cache_allocation_most_reliable,
	k_texture_cache_allocation_count
};

enum e_texture_cache_block_type
{
	_texture_cache_block_type_all = 0,
	_texture_cache_block_type_lightmaps,
	_texture_cache_block_type_screenshot
};

/* The flags of _texture_cache_bitmap_get_hardware_format. */
enum
{
	_texture_cache_block_bit = 0,
	_texture_cache_load_bit,
	_texture_cache_high_resolution_only_bit,
	_texture_cache_important_bit,
	_texture_cache_predicted_bit
};

/* ---------- macros */

#ifndef DEBUG
// Release versions leave out where the allocation was made, in the calls as in the function itself.
#define texture_cache_malloc(size, allocation_speed, file, line, user_data, idle_proc, termination_proc) texture_cache_malloc(size, allocation_speed, user_data, idle_proc, termination_proc)
#define texture_cache_malloc_internal(size, alignment, file, line, user_data, idle_proc, termination_proc) texture_cache_malloc_internal(size, alignment, user_data, idle_proc, termination_proc)
#define texture_cache_free(pointer, file, line) texture_cache_free(pointer)
#endif

/* ---------- forward declarations */

struct D3DBaseTexture;

/* ---------- types */

struct bitmap_data;

struct texture_cache_debug_options_definition
{
	bool display_mipmap_bias;
	bool display_cache_graph;
	bool display_cache_list;
	bool force_low_detail;
	bool force_medium_detail;
	bool force_high_detail;
	bool status;
	bool usage;
	bool block_warning;
	bool lod_bias;
	bool dynamic_low_detail_texture;
};

class c_texture_cache_allocation : public c_allocation_base
{
public:
	c_texture_cache_allocation();
	c_texture_cache_allocation(void (*idle_proc)(void *, void *), void (*termination_proc)(void *, void *));

	virtual void *ALLOCATE(unsigned int size, char const *file, long line, char const *type, char const *subtype, char const *name);
	virtual void DEALLOCATE(void *pointer, char const *file, long line);

private:
	void (*m_idle_proc)(void *, void *);
	void (*m_termination_proc)(void *, void *);
};

/* ---------- prototypes */

void texture_cache_new(void);
void texture_cache_delete(void);
void texture_cache_open(void);
void texture_cache_close(void);
void texture_cache_idle(void);
bool texture_cache_bitmap_new(long tag_index, bitmap_data *bitmap);
void texture_cache_bitmap_delete(bitmap_data *bitmap);
D3DBaseTexture *get_specified_texture(bitmap_data *, e_texture_size, bool, bool, bool *);
void *_texture_cache_bitmap_get_hardware_format(bitmap_data *bitmap, long flags, real lod_bias);
void texture_cache_flush(void);
void texture_cache_debug_render(void);
void *texture_cache_malloc(long);
void texture_cache_free(void *);

/* ---------- globals */

extern texture_cache_debug_options_definition texture_cache_debug_options;
extern long g_texture_cache_lruv_age;
extern bool g_texture_cache_allow_fast_path;
extern c_texture_cache_allocation *g_texture_cache_allocation;

/* ---------- inline code */

__forceinline void *_texture_cache_bitmap_get_hardware_format_very_fast(bitmap_data *bitmap)
{
	void *hardware_format = NULL;

#ifdef DEBUG
	if (g_texture_cache_allow_fast_path && bitmap->hardware_format_lruv_age > g_texture_cache_lruv_age)
#else
	if (bitmap->hardware_format_lruv_age > g_texture_cache_lruv_age)
#endif
	{
		hardware_format = bitmap->hardware_format;
	}

	return hardware_format;
}

inline void *texture_cache_bitmap_load(bitmap_data *bitmap, real lod_bias)
{
	void *hardware_format = _texture_cache_bitmap_get_hardware_format_very_fast(bitmap);

	if (!hardware_format)
	{
		hardware_format = _texture_cache_bitmap_get_hardware_format(bitmap, FLAG(_texture_cache_block_bit) | FLAG(_texture_cache_load_bit), lod_bias);
	}

	return hardware_format;
}

inline void *texture_cache_bitmap_precache(bitmap_data *bitmap, real lod_bias)
{
	void *hardware_format = _texture_cache_bitmap_get_hardware_format_very_fast(bitmap);

	if (!hardware_format)
	{
		hardware_format = _texture_cache_bitmap_get_hardware_format(bitmap, FLAG(_texture_cache_load_bit), lod_bias);
	}

	return hardware_format;
}

inline void *texture_cache_bitmap_loaded(bitmap_data *bitmap, real lod_bias)
{
	void *hardware_format = _texture_cache_bitmap_get_hardware_format_very_fast(bitmap);

	if (!hardware_format)
	{
		hardware_format = _texture_cache_bitmap_get_hardware_format(bitmap, 0, lod_bias);
	}

	return hardware_format;
}

inline void *texture_cache_bitmap_high_resolution_load(bitmap_data *bitmap)
{
	void *hardware_format = _texture_cache_bitmap_get_hardware_format_very_fast(bitmap);

	if (!hardware_format)
	{
		hardware_format = _texture_cache_bitmap_get_hardware_format(bitmap, FLAG(_texture_cache_block_bit) | FLAG(_texture_cache_load_bit) | FLAG(_texture_cache_high_resolution_only_bit), 0.0f);
	}

	return hardware_format;
}

inline void *texture_cache_bitmap_high_resolution_precache(bitmap_data *bitmap)
{
	void *hardware_format = _texture_cache_bitmap_get_hardware_format_very_fast(bitmap);

	if (!hardware_format)
	{
		hardware_format = _texture_cache_bitmap_get_hardware_format(bitmap, FLAG(_texture_cache_load_bit) | FLAG(_texture_cache_high_resolution_only_bit), 0.0f);
	}

	return hardware_format;
}

inline void *texture_cache_bitmap_high_resolution_important_precache(bitmap_data *bitmap)
{
	void *hardware_format = _texture_cache_bitmap_get_hardware_format_very_fast(bitmap);

	if (!hardware_format)
	{
		hardware_format = _texture_cache_bitmap_get_hardware_format(bitmap, FLAG(_texture_cache_load_bit) | FLAG(_texture_cache_high_resolution_only_bit) | FLAG(_texture_cache_important_bit), 0.0f);
	}

	return hardware_format;
}

inline void *texture_cache_bitmap_high_resolution_loaded(bitmap_data *bitmap)
{
	void *hardware_format = _texture_cache_bitmap_get_hardware_format_very_fast(bitmap);

	if (!hardware_format)
	{
		hardware_format = _texture_cache_bitmap_get_hardware_format(bitmap, FLAG(_texture_cache_high_resolution_only_bit), 0.0f);
	}

	return hardware_format;
}

#endif // __TEXTURE_CACHE_H__
