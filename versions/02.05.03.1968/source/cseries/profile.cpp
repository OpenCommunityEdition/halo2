/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/profile.h"
#include "main/console.h"
#include <stdlib.h>

/* ---------- constants */

enum
{
	MAXIMUM_PROFILE_SECTIONS = 2048,

	k_profile_cpu_maximum_stack_depth = 128,

	k_profile_attribution_maximum_stack_depth = 16,
	k_profile_attribution_maximum_subsystem_count = 32,
	k_profile_attribution_maximum_legend_count = 4,

	k_profile_color_count = 11
};

/* What a value measures, which decides the scale of its graph. */
enum e_profile_summary_mode
{
	_profile_summary_all = 0,
	_profile_summary_objects,
	_profile_summary_graphics,
	_profile_summary_ai,
	_profile_summary_game_state,
	k_profile_summary_mode_count
};

/* ---------- types */

struct profile_timesection
{
	__int64 start_time;
	real elapsed_msec;
	long count;
};

struct s_profile_globals
{
	__int64 timer_frequency;
	bool calibrated;

	/* requests, which take effect at the start of the next frame */
	e_profile_mode mode_change_pending;
	bool reset_pending;
	bool activation_change_pending;
	bool activation_change_active;
	bool freeze_toggle_pending;
	char const *activation_change_name;

	short section_count;
	profile_section *sections[MAXIMUM_PROFILE_SECTIONS];

	bool enabled;
	e_profile_mode current_profile_mode;
	long interval_type;
	bool profile_interval_active;
	long interval_index;
	bool frozen;
	__int64 interval_start_time;
	__int64 last_dump_time;

	bool cpu_profile_enabled;
	bool cpu_profile_active;
	short cpu_profile_stack_depth;
	profile_section *cpu_profile_stack[k_profile_cpu_maximum_stack_depth];

	bool fastcap_enabled;
	bool fastcap_active;

	real interval_msec[k_profile_interval_count];

	long attribution_system;
	bool attribution_active;
	long attribution_stack_depth;
	long attribution_stack[k_profile_attribution_maximum_stack_depth];
	long attribution_subsystem_count;
	profile_timesection attribution_inclusive[k_profile_attribution_maximum_subsystem_count];
	profile_timesection attribution_exclusive[k_profile_attribution_maximum_subsystem_count];
};

/* ---------- prototypes */

void profile_set_mode_immediate(e_profile_mode mode); // static, not matched yet
void profile_calibrate(void); // static, not matched yet
void profile_interval_begin(void); // static, not matched yet
void profile_interval_end(void); // static, not matched yet
bool string_has_prefix(char const *string, char const *prefix);

/* ---------- globals */

bool profile_summary_enabled = false;

char const *k_profile_summary_names[k_profile_summary_mode_count] =
{
	"all",
	"objects",
	"graphics",
	"ai",
	"game-state"
};

bool profile_summary_objects_enabled = true;
bool profile_summary_graphics_enabled = true;
bool profile_summary_ai_enabled = true;
static s_profile_globals profile_globals;
static long g_profile_summary_mode;

/* ---------- code */

void profile_initialize(void)
{
	profile_calibrate();
	profile_set_mode_immediate(_profile_mode_none);
}

void profile_dispose(void)
{
}

bool profile_active(void)
{
	return profile_globals.enabled && profile_globals.current_profile_mode != _profile_mode_none;
}

void profile_summary_cycle(void)
{
	if (!profile_summary_enabled)
	{
		profile_summary_enabled = true;
		g_profile_summary_mode = _profile_summary_all;
	}
	else
	{
		g_profile_summary_mode++;
	}

	switch (g_profile_summary_mode)
	{
	case _profile_summary_all:
		profile_summary_objects_enabled = true;
		profile_summary_graphics_enabled = true;
		profile_summary_ai_enabled = true;
		break;

	case _profile_summary_objects:
		profile_summary_objects_enabled = true;
		profile_summary_graphics_enabled = false;
		profile_summary_ai_enabled = false;
		break;

	case _profile_summary_graphics:
		profile_summary_objects_enabled = false;
		profile_summary_graphics_enabled = true;
		profile_summary_ai_enabled = false;
		break;

	case _profile_summary_ai:
		profile_summary_objects_enabled = false;
		profile_summary_graphics_enabled = false;
		profile_summary_ai_enabled = true;
		break;

	case _profile_summary_game_state:
		profile_summary_objects_enabled = true;
		profile_summary_graphics_enabled = false;
		profile_summary_ai_enabled = true;
		break;

	default:
		profile_summary_enabled = false;
		break;
	}

	console_printf("summary: %s", profile_summary_enabled ? k_profile_summary_names[g_profile_summary_mode] : "disabled");
}

__int64 profile_get_time(void)
{
	__int64 time = RDTSC();

	return time;
}

void profile_frame_end(void)
{
	if (profile_globals.enabled && profile_globals.interval_type == _profile_interval_frame && !profile_globals.frozen)
	{
		profile_interval_end();
	}
}

void profile_render_start(void)
{
	if (profile_globals.enabled && profile_globals.interval_type == _profile_interval_render && !profile_globals.frozen)
	{
		profile_interval_begin();
	}
}

void profile_render_end(void)
{
	if (profile_globals.enabled && profile_globals.interval_type == _profile_interval_render && !profile_globals.frozen)
	{
		profile_interval_end();
	}
}

void profile_game_tick_start(void)
{
	if (profile_globals.enabled && profile_globals.interval_type == _profile_interval_game_tick && !profile_globals.frozen)
	{
		profile_interval_begin();
	}
}

void profile_game_tick_end(void)
{
	if (profile_globals.enabled && profile_globals.interval_type == _profile_interval_game_tick && !profile_globals.frozen)
	{
		profile_interval_end();
	}
}

bool string_has_prefix(char const *string, char const *prefix) // static, but nothing calls it yet
{
	bool result = true;

	while (*prefix)
	{
		if (*prefix != *string)
		{
			result = false;
			break;
		}

		prefix++;
		string++;
	}

	return result;
}
