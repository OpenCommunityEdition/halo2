/* ---------- headers */

#include "cseries/cseries.h"
#include "bink/bink_playback.h"
#include "bink/bink_sdk.h"
#include "rasterizer/rasterizer.h"

/* ---------- constants */

enum
{
	k_maximum_bink_pointer_blocks = 16,
	k_bink_memory_pool_size = 4 * MEG,
	k_bink_memory_pool_extra_size = 16 * MEG,
	k_bink_texture_header_size = 32,
	k_bink_surface_type_count = 7,

	/* In kilobytes. */
	k_bink_stolen_memory_tolerance = 32
};

/* ---------- types */

struct _bink_globals
{
	bool initialized;
	bool temporary_throttle_set;
	bool time_to_decompress_next_frame;
	bool map_load_complete;
	bool movie_finished;
	unsigned long playback_flags;
	HBINK bink;
	short bink_frame_width;
	short bink_frame_height;
	long surface_type;
	void const *texture;
	byte texture_header[k_bink_texture_header_size];

	struct _debug_info
	{
		long previous_skipped_frames;
		long previous_skipped_blits;
		long previous_desired_frame_index;
		long desired_frame_index;
		long display_skipped_frames;
		long display_skipped_blits;
		long display_frames;
	} debug_info;

	rasterizer_dynamic_screen_geometry_parameters screen_geometry_parameters;
	void *memory_pool_base;
	long memory_pool_offset;
	long memory_pool_size;
};

/* ---------- prototypes */

void bink_playback_update_internal(bool render_time_update); // static, not matched yet
bool is_all_bink_memory_free(void);
void bink_decompress_audio_frame(void);

/* ---------- globals */

/* In kilobytes. */
static void *bink_pointer_list[k_maximum_bink_pointer_blocks];
_bink_globals bink_globals;
static long bink_pointer_count;

/* ---------- code */

bool bink_playback_active(void)
{
	return bink_globals.bink && bink_globals.initialized;
}

bool bink_playback_ui_rendering_inhibited(void)
{
	return bink_globals.initialized && TEST_FLAG(bink_globals.playback_flags, _bink_playback_dont_render_ui_bit);
}

void bink_playback_update(void)
{
	bink_playback_update_internal(false);
}

/* The message says where in the code this is, for a debugger. */
bool bink_playback_in_progress(void)
{
	return bink_globals.bink != NULL;
}

bool is_all_bink_memory_free(void) // static, but nothing calls it yet
{
	bool all_bink_memory_is_free = true;
	short pointer_index = 0;

	for (pointer_index = 0; pointer_index < bink_pointer_count; pointer_index++)
	{
		if (bink_pointer_list[pointer_index])
		{
			all_bink_memory_is_free = false;
		}
	}

	return all_bink_memory_is_free;
}

void bink_decompress_audio_frame(void) // static, but nothing calls it yet
{
}
