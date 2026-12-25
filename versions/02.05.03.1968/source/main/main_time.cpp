/* ---------- headers */

#include "cseries/cseries.h"
#include "main/main_time.h"
#include "rasterizer/rasterizer_globals.h"
#include "rasterizer/xbox/rasterizer_xbox_main.h"
#include <stdio.h>
#include <xtl.h>

/* ---------- constants */

enum
{
	k_main_time_default_vblank_rate = 60,
	k_main_time_maximum_vblank_interval = 5,
	k_main_time_failures_before_faildown = 4,
	k_main_time_vblanks_before_restore = 15,
	k_main_time_frame_delta_history_count = 15,
	k_main_time_gpu_crash_timeout_milliseconds = 5000,
	k_main_time_vblank_timeout_milliseconds = 1000,
	k_main_time_profile_string_length = 512
};

/* ---------- types */

/* Vblank intervals are the number of vertical blanks that a frame stays on the screen. */
struct s_main_time_globals
{
	bool temporary_throttle_control;
	bool temporary_throttle;
	long last_game_time;
	__int64 last_milliseconds;
	__int64 last_vblank_index;
	__int64 last_initial_vblank_index;
	__int64 last_achieved_vblank_index;
	__int64 last_present_vblank_index;
	short vblank_interval;
	short minimum_vblank_interval;
	bool frame_rate_locked;
	short vblank_interval_failure_counts[k_main_time_maximum_vblank_interval + 1];
	__int64 vblank_interval_failure_indices[k_main_time_maximum_vblank_interval + 1];
	short next_frame_delta_index;
	short frame_deltas[k_main_time_frame_delta_history_count];
	char profile_string[k_main_time_profile_string_length];
};

/* ---------- prototypes */

void __cdecl main_time_vertical_blank_interrupt_handler(void const *vblank_data);

/* ---------- globals */

static s_main_time_globals main_time_globals = { false };

/* ---------- code */

void main_time_reset(void)
{
	main_time_globals.last_vblank_index = rasterizer_globals.vblank_index;
}

/* Extends the 32 bits of the system's clock to 64. */
void __cdecl main_time_vertical_blank_interrupt_handler(void const *vblank_data) // static, but nothing calls it yet
{
	long frame_delta = rasterizer_vblank_callback(vblank_data);

	if (frame_delta > 0)
	{
		main_time_globals.frame_deltas[main_time_globals.next_frame_delta_index] = frame_delta;
		main_time_globals.next_frame_delta_index = (main_time_globals.next_frame_delta_index + 1) % k_main_time_frame_delta_history_count;
	}
}
