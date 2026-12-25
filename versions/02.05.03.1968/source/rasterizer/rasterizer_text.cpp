/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"
#include "memory/static_arrays.h"
#include "rasterizer/rasterizer_text.h"
#include "text/font_cache.h"

/* ---------- constants */

enum
{
	k_hardware_character_count = 512,
	k_hardware_character_cache_bitmap_width = 256,
	k_hardware_character_cache_bitmap_height = 256,
	k_maximum_utf32_string_length = 2048
};

/* ---------- types */

struct s_hardware_character
{
	e_character_data_index character_data_index;
	short x0;
	short y0;
#ifdef DEBUG
	short x1;
	short y1;
#endif
};

struct s_hardware_character_cache_globals
{
	bool initialized;
	short read_index;
	short write_index;
	short x0;
	short y0;
	short maximum_character_height;
	bitmap_data *bitmap;
	c_static_array<s_hardware_character, k_hardware_character_count> hardware_character_data;
};

/* ---------- prototypes */

static __inline void lock_rasterizer_text_data(void);
static __inline void unlock_rasterizer_text_data(void);

/* ---------- globals */

static s_hardware_character_cache_globals hardware_character_cache_globals;

/* ---------- code */

static __inline void lock_rasterizer_text_data(void)
{
}

static __inline void unlock_rasterizer_text_data(void)
{
}

void rasterizer_text_cache_flush(void);

void rasterizer_text_cache_dispose(void)
{
	lock_rasterizer_text_data();
	if (hardware_character_cache_globals.initialized)
	{
		rasterizer_text_cache_flush();
		bitmap_delete(hardware_character_cache_globals.bitmap);
		hardware_character_cache_globals.initialized = false;
	}
	unlock_rasterizer_text_data();
}
