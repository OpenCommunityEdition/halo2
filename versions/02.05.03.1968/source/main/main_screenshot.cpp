/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"
#include "main/main_screenshot.h"
#include <stdio.h>

/* ---------- constants */

enum
{
	k_maximum_screenshot_size = 32,
	k_maximum_screenshot_downsample_shift = 5,

	k_screenshot_cubemap_size = 256,
	k_screenshot_cubemap_tile_count_x = 4,
	k_screenshot_cubemap_tile_count_y = 3,

	k_screenshot_filename_size = 256
};

/* ---------- types */

struct s_screenshot_globals
{
	bool in_progress;
	bool disable_hud;
	bool take_screenshot;
	bool take_screenshot_with_depth;
	bool save_screenshot_as_tga;
	bool save_camera_to_file;
	bool capture_cubemap;
	bool jittered;
	long size_multiple;

	/* The screen is made smaller by this power of two, for sizes below one. */
	long downsample_shift;

	char filename[k_screenshot_filename_size];
	bitmap_data *bloom_bitmap;
};

struct s_movie_globals
{
	bool in_progress;
	long recording_start_tick;
	long recording_stop_tick;
	long recording_frame_index;
	long recording_frame_mod_index;
	long recording_frame_mod_count;
	real recording_dt;
	bool distributed_recording;
};

/* ---------- globals */

static s_screenshot_globals screenshot_globals;
static s_movie_globals movie_globals;

/* ---------- code */

/* The faces lie in a cross of four by three tiles; the other tiles have no face. */
bool screenshot_in_progress(void)
{
	return screenshot_globals.in_progress;
}

bool movie_recording(void);

real movie_recording_timestep(void)
{
	return movie_recording() ? movie_globals.recording_dt : 0.0f;
}
