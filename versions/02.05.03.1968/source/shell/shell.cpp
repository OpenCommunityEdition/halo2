/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include "cseries/async.h"
#include "cseries/cseries_errors.h"
#include "cseries/debug_memory.h"
#include "cseries/runtime_state.h"
#include "input/input_xbox.h"
#include "math/real_math.h"
#include "rasterizer/xbox/rasterizer_xbox_main.h"
#include "saved_games/game_state.h"
#include "shell/shell.h"
#include "sound/sound_manager.h"
#include "text/font_group.h"

/* ---------- constants */

/* The original has __DATE__ and __TIME__. */
#define BUILD_DATE "May  3 2003"
#define BUILD_TIME "23:54:15"

/* ---------- globals */

static unsigned char shell_application_paused = false;

/* ---------- public code */

unsigned char shell_initialize(void)
{
	unsigned char success = false;

	cseries_initialize();
	runtime_state_initialize();
	system_debug_memory("after cseries_initialize()");

	if (shell_platform_initialize())
	{
		system_debug_memory("after shell_platform_initialize()");
		real_math_initialize();
		system_debug_memory("after real_math_initialize()");
		async_initialize();
		system_debug_memory("after async_initialize()");
		font_initialize();
		system_debug_memory("after font_initialize()");
		errors_initialize();
		system_debug_memory("after errors_initialize()");
		tag_files_open();
		system_debug_memory("after tag_files_open()");
		game_state_initialize();
		system_debug_memory("after game_state_initialize()");
		rasterizer_initialize();
		system_debug_memory("after rasterizer_initialize()");

		if (rasterizer_is_initialized())
		{
			input_initialize();
			system_debug_memory("after input_initialize()");
			sound_initialize();
			system_debug_memory("after sound_initialize()");

			success = true;
		}

		shell_platform_verify();
	}

	return success;
}

void shell_dispose(void)
{
	sound_dispose();
	input_dispose();
	rasterizer_dispose();
	real_math_dispose();
	tag_files_close();
	errors_dispose();
	font_dispose();
	async_dispose();
	shell_platform_dispose();
	runtime_state_dispose();
	cseries_dispose();
}

unsigned char shell_application_is_paused(void)
{
	return shell_application_paused;
}

void shell_application_pause(unsigned char paused)
{
	if (shell_application_paused != paused)
	{
		shell_application_paused = paused;
		shell_screen_pause(paused);
	}
}

long shell_application_type(void)
{
	long application_type = _shell_application_game;

	return application_type;
}

char const *shell_get_version(void)
{
	return "halo2  " BUILD_CONFIGURATION " xbox " BUILD_STRING "  " BUILD_DATE " " BUILD_TIME;
}
