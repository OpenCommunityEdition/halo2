/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"
#include "cache/physical_memory_map.h"
#include "cache/texture_cache.h"
#include "memory/data.h"
#include "memory/lruv_cache.h"
#include <xtl.h>
#include <xmmintrin.h>

/* ---------- constants */

enum
{
	k_maximum_cached_textures = 512,
	k_maximum_predicted_textures = 200,
	k_maximum_textures_predicted_per_idle = 5,

	k_texture_cache_page_size_bits = 13,
	k_texture_cache_page_size = 1 << k_texture_cache_page_size_bits,
	k_texture_cache_allocation_maximum_size = 0x2000000,

	/* Blocks used within this many frames are in use. */
	k_texture_cache_locked_age = 5,

	k_low_detail_texture_max_size = 8,

	k_stolen_block_signature = 0x2281972,

	k_texture_cache_mipmap_bias_bitmap_count = 5
};

/* ---------- types */

/* Precedes the memory that texture_cache_malloc returns. */
struct s_stolen_block_info
{
	long cache_block_index;
	unsigned long signature;
	void *user_address;
	long size;
	void *user_data;
#ifdef DEBUG
	char const *file;
	long line;
	long magic_number;
#endif
	void (*idle_proc)(void *pointer, void *user_data);
	void (*termination_proc)(void *pointer, void *user_data);
	s_stolen_block_info *prev;
	s_stolen_block_info *next;
};

struct s_xbox_texture_cache_globals
{
	s_data_array *textures;
	s_data_array *predicted_textures;
	s_stolen_block_info *stolen_blocks;
	void *standard_cache_base_address;
	s_lruv_cache *standard_cache;
	bool low_detail_cache_available;
	void *low_detail_cache_base_address;

	/* While it is positive, textures of blocking_type do not make do with their low detail version. */
	long blocking_frame_count;
	e_texture_cache_block_type blocking_type;

	bool stolen_memory;
	bool closing;
	bool stabbed;
	bool environment_texture_disabled;
	real lod_bias;
	unsigned long next_periodic_idle_time;

	/* Since the last idle. */
	long loaded_texture_count;

	bitmap_data *mipmap_bias_bitmaps[k_texture_cache_mipmap_bias_bitmap_count];
};

/* ---------- prototypes */

void texture_cache_purge_low_detail_textures(void);

/* ---------- globals */

static s_xbox_texture_cache_globals xbox_texture_cache_globals;

/* ---------- code */

void texture_cache_purge_low_detail_textures(void) // static, but nothing calls it yet
{
	if (xbox_texture_cache_globals.low_detail_cache_base_address)
	{
		physical_memory_free(xbox_texture_cache_globals.low_detail_cache_base_address);
		xbox_texture_cache_globals.low_detail_cache_base_address = NULL;
	}
}
