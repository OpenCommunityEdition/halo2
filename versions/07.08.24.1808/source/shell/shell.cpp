/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files.h"
#include "cseries/async.h"
#include "cseries/cseries_errors.h"
#include "cseries/cseries_windows.h"
#include "cseries/debug_memory.h"
#include "cseries/runtime_state.h"
#include "editor/editor_stubs.h"
#include "input/input_xbox.h"
#include "main/game_preferences.h"
#include "main/licensing.h"
#include "main/main_time.h"
#include "math/real_math.h"
#include "rasterizer/xbox/rasterizer_xbox_main.h"
#include "saved_games/game_state.h"
#include "scenario/scenario.h"
#include "shell/shell.h"
#include "sound/sound_manager.h"
#include "text/font_group.h"

#include <windows.h>

/* ---------- constants */

/* sapien's own files are compiled with their full path and with /ZI, see match_line_base */
#ifdef SAPIEN_BUILD
#define THIS_FILE "e:\\h2v\\main\\source\\shell\\shell.cpp"
#else
#define THIS_FILE "..\\shell\\shell.cpp"
#endif

/* tool and guerilla show no game */
#if defined(TOOL_BUILD) || defined(GUERILLA_BUILD)
#define SHELL_WITHOUT_GAME
#endif

/* The original has __DATE__ and __TIME__. */
#define BUILD_DATE "Aug 24 2007"
#define BUILD_PLATFORM "pc"
#if defined(TOOL_BUILD)
#define BUILD_TARGET "tool"
#define BUILD_TIME "18:10:30"
#elif defined(SAPIEN_BUILD)
#define BUILD_TARGET "sapien"
#define BUILD_TIME "18:10:29"
#else
#define BUILD_TARGET "h2guerilla"
#define BUILD_TIME "18:10:30"
#endif

enum
{
	k_maximum_command_line_length = 32768,
	k_maximum_command_line_arguments = 1024,
	k_maximum_monitor_index = 9
};

/* Where parse_command_line is; the names are ours. */
enum e_command_line_state
{
	_command_line_state_white_space = 0,
	_command_line_state_argument,
	_command_line_state_quote_opened,
	_command_line_state_quote_closed,
	_command_line_state_quoted_argument,
	_command_line_state_finished
};

/* ---------- types */

struct s_compatible_build
{
	long build_number;
	char const *build_string;
};

/* ---------- prototypes */

void scenario_signature_initialize(void); /* scenario/scenario_signature.cpp */
static void parse_command_line(wchar_t *command_line, wchar_t **arguments, long maximum_argument_count, long *argument_count);

/* ---------- globals */

static s_compatible_build const k_compatible_builds[] =
{
	{ 11081, "11081.07.04.30.0934.main" },
	{ BUILD_NUMBER, BUILD_STRING }
};

static bool shell_application_paused = false;
static long shell_command_line_flags[k_number_of_shell_command_line_flags];

/* ---------- public code */

/* Nobody calls it and its name is not known. */
void shell_unused(void)
{
}

bool shell_initialize(char const *executable_path)
{
	match_line_base(224);
	bool success = false;

	scenario_signature_initialize();
	cseries_initialize();
	runtime_state_shell_initialize();
	system_debug_memory_internal("after cseries_initialize()", THIS_FILE, __LINE__Var + 13);

	for (long flag_index = 0; flag_index < k_number_of_shell_command_line_flags; flag_index++)
	{
		shell_command_line_flags[flag_index] = 0;
	}

	wchar_t *system_command_line = GetCommandLineW();

	if (system_command_line)
	{
		wchar_t command_line[k_maximum_command_line_length];

		wcsncpy_s(command_line, NUMBEROF(command_line), system_command_line, _TRUNCATE);

		wchar_t *args[k_maximum_command_line_arguments] = { NULL };
		long argc;

		parse_command_line(command_line, args, NUMBEROF(args), &argc);

		for (long argument_index = 0; argument_index < argc; argument_index++)
		{
			if (_wcsicmp(args[argument_index], L"-windowed") == 0)
			{
				shell_command_line_flags[_shell_command_line_flag_windowed] = 1;
			}
			else if (_wcsicmp(args[argument_index], L"-novsync") == 0)
			{
				shell_command_line_flags[_shell_command_line_flag_no_vsync] = 1;
			}
			else if (_wcsnicmp(args[argument_index], L"-monitor:", 9) == 0)
			{
				long monitor_index = _wtoi(args[argument_index] + 9);

				monitor_index = PIN(monitor_index, 0, k_maximum_monitor_index);
				shell_command_line_flags[_shell_command_line_flag_monitor] = monitor_index;
			}
			else if (_wcsicmp(args[argument_index], L"-nosound") == 0)
			{
				sound_disable();
				shell_command_line_flags[_shell_command_line_flag_no_sound] = 1;
			}
			else if (_wcsicmp(args[argument_index], L"-highquality") == 0)
			{
				shell_command_line_flags[_shell_command_line_flag_high_quality] = 1;
			}
		}
	}

	if (shell_platform_initialize())
	{
		system_debug_memory_internal("after shell_platform_initialize()", THIS_FILE, __LINE__Var + 196);
		errors_initialize();
		system_debug_memory_internal("after errors_initialize()", THIS_FILE, __LINE__Var + 200);

		if (shell_command_line_flag_is_set((e_shell_command_line_flag)_shell_command_line_flag_seconds_before_sign_change))
		{
			system_milliseconds_start_before_sign_change(shell_command_line_flag_get((e_shell_command_line_flag)_shell_command_line_flag_seconds_before_sign_change) * 1000);
		}

		real_math_initialize();
		system_debug_memory_internal("after real_math_initialize()", THIS_FILE, __LINE__Var + 210);
		async_initialize();
		system_debug_memory_internal("after async_initialize()", THIS_FILE, __LINE__Var + 212);
		global_preferences_initialize();
		system_debug_memory_internal("after global_preferences_initialize()", THIS_FILE, __LINE__Var + 214);
#ifndef SHELL_WITHOUT_GAME
		font_initialize();
		system_debug_memory_internal("after font_initialize()", THIS_FILE, __LINE__Var + 217);
#endif
		success = tag_files_open();
		system_debug_memory_internal("after tag_files_open()", THIS_FILE, __LINE__Var + 220);

		if (success)
		{
#ifndef SHELL_WITHOUT_GAME
			system_debug_memory_internal("after animation_cache_new()", THIS_FILE, __LINE__Var + 227);
			game_state_initialize();
			system_debug_memory_internal("after game_state_initialize()", THIS_FILE, __LINE__Var + 229);
			success = rasterizer_initialize();

			if (success)
			{
				system_debug_memory_internal("after rasterizer_initialize()", THIS_FILE, __LINE__Var + 244);
				licensing_initialize();
				licensing_update();

				if (shell_application_type() == _shell_application_game && !licensing_is_valid())
				{
					licensing_set(_licsec_unknown0, true);
				}

				input_initialize();
				system_debug_memory_internal("after input_initialize()", THIS_FILE, __LINE__Var + 259);
				sound_initialize();
				system_debug_memory_internal("after sound_initialize()", THIS_FILE, __LINE__Var + 261);

				success = true;
			}
#endif

			if (success)
			{
				shell_platform_verify();
			}
		}
	}

	return success;
}

/* Cuts the command line into its arguments, in place. */
static void parse_command_line(wchar_t *command_line, wchar_t **arguments, long maximum_argument_count, long *argument_count)
{
	wchar_t *source = command_line;
	wchar_t *destination = NULL;
	long count = 0;
	long state = _command_line_state_white_space;

	while (state != _command_line_state_finished)
	{
		switch (state)
		{
		case _command_line_state_white_space:
			switch (*source)
			{
			case '\0':
				state = _command_line_state_finished;
				break;
			case ' ':
			case '\t':
				source++;
				break;
			case '"':
				source++;
				state = _command_line_state_quote_opened;
				break;
			default:
				state = _command_line_state_argument;
				break;
			}

			if (state == _command_line_state_quote_opened || state == _command_line_state_argument)
			{
				count++;

				if (count < maximum_argument_count)
				{
					arguments[count - 1] = source;
				}
				else
				{
					state = _command_line_state_finished;
				}
			}
			break;
		case _command_line_state_argument:
			switch (*source)
			{
			case '\0':
				state = _command_line_state_finished;
				break;
			case ' ':
			case '\t':
				*source = '\0';
				source++;
				state = _command_line_state_white_space;
				break;
			default:
				source++;
				break;
			}
			break;
		case _command_line_state_quote_opened:
			switch (*source)
			{
			case '\0':
				state = _command_line_state_finished;
				break;
			case '"':
				destination = source;
				source++;
				state = _command_line_state_quote_closed;
				break;
			default:
				source++;
				break;
			}
			break;
		case _command_line_state_quote_closed:
			switch (*source)
			{
			case '\0':
				*destination = '\0';
				state = _command_line_state_finished;
				break;
			case ' ':
			case '\t':
				source++;
				*destination = '\0';
				state = _command_line_state_white_space;
				break;
			case '"':
				source++;
				destination++;
				state = _command_line_state_quoted_argument;
				break;
			default:
				destination++;
				state = _command_line_state_quoted_argument;
				break;
			}
			break;
		case _command_line_state_quoted_argument:
			switch (*source)
			{
			case '\0':
				*destination = '\0';
				state = _command_line_state_finished;
				break;
			case '"':
				source++;
				state = _command_line_state_quote_closed;
				break;
			default:
				*destination = *source;
				destination++;
				source++;
				break;
			}
			break;
		}
	}

	*argument_count = count;
}

/* Nobody calls these two; their names are ours. */
char const *shell_get_unused_string(void)
{
	return "";
}

long shell_get_unused_index(void)
{
	return NONE;
}

void shell_dispose(void)
{
#ifndef SHELL_WITHOUT_GAME
	game_state_dispose();
	sound_dispose();
	input_dispose();
	rasterizer_dispose();
#endif
	real_math_dispose();
	tag_files_close();
	errors_dispose();
#ifndef SHELL_WITHOUT_GAME
	font_dispose();
#endif
	async_dispose();
	shell_platform_dispose();
	runtime_state_shell_dispose();
	cseries_dispose();
}

bool shell_application_is_paused(void)
{
	return shell_application_paused;
}

void shell_application_pause(bool paused)
{
	if (shell_application_paused != paused)
	{
		shell_application_paused = paused;
#ifndef SHELL_WITHOUT_GAME
		shell_screen_pause(paused);
#endif

		if (!paused)
		{
			main_time_reset();
		}
	}
}

e_shell_application_type shell_application_type(void)
{
#if defined(SAPIEN_BUILD)
	e_shell_application_type application_type = game_in_editor() ? _shell_application_editor : _shell_application_tool;
#elif defined(SHELL_WITHOUT_GAME)
	e_shell_application_type application_type = _shell_application_tool;
#else
	e_shell_application_type application_type = _shell_application_game;
#endif

	return application_type;
}

e_shell_tool_type shell_tool_type(void)
{
#if defined(TOOL_BUILD)
	e_shell_tool_type tool_type = _shell_tool_command_line;
#elif defined(SAPIEN_BUILD) || defined(GUERILLA_BUILD)
	e_shell_tool_type tool_type = _shell_tool_interactive;
#else
	e_shell_tool_type tool_type = _shell_tool_invalid;
#endif

	return tool_type;
}

char const *shell_get_version(void)
{
	return BUILD_TARGET "  " BUILD_CONFIGURATION " " BUILD_PLATFORM " " BUILD_STRING "  " BUILD_DATE " " BUILD_TIME;
}

char const *shell_get_target(void)
{
	return BUILD_TARGET;
}

bool shell_build_number_is_compatible(long build_number)
{
	bool compatible = false;

	for (long build_index = 0; build_index < NUMBEROF(k_compatible_builds); build_index++)
	{
		if (build_number == k_compatible_builds[build_index].build_number)
		{
			compatible = true;
			break;
		}
	}

	return compatible;
}

bool shell_build_string_is_compatible(char const *build_string)
{
	bool compatible = false;

	for (long build_index = 0; build_index < NUMBEROF(k_compatible_builds); build_index++)
	{
		if (strcmp(build_string, k_compatible_builds[build_index].build_string) == 0)
		{
			compatible = true;
			break;
		}
	}

	return compatible;
}

bool is_dedicated_server(void)
{
	return false;
}

bool shell_command_line_flag_is_set(e_shell_command_line_flag flag)
{
	match_line_base(960);
	match_assert(THIS_FILE, __LINE__Var + 1, flag >=0 && flag < k_number_of_shell_command_line_flags);

	return shell_command_line_flags[flag] != 0;
}

long shell_command_line_flag_get(e_shell_command_line_flag flag)
{
	match_line_base(966);
	match_assert(THIS_FILE, __LINE__Var + 1, flag >=0 && flag < k_number_of_shell_command_line_flags);

	return shell_command_line_flags[flag];
}
