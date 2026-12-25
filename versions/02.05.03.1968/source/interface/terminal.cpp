/* ---------- headers */

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "cseries/cseries.h"
#include "interface/terminal.h"
#include "main/console.h"
#include "math/color_math.h"
#include "memory/data.h"
#include "text/draw_string.h"

/* ---------- constants */

enum
{
	k_output_maximum_lines = 32,
	k_terminal_printf_maximum_line_length = 255,
	k_scroll_minimum_characters = 20,
	k_scroll_maximum_characters = 60
};

/* ---------- macros */

#define output_line_get(index) (DATUM_GET(terminal_globals.output_lines, (index), output_line_datum))

/* ---------- types */

struct output_line_datum
{
	short identifier;
	long newer_line_index;
	long older_line_index;
	bool tabstop;
	char buffer[k_terminal_printf_maximum_line_length + 1];
	real_argb_color color;
	real timer;
};

struct s_terminal_globals
{
	bool initialized;
	bool console_output;
	bool suppress_output;
	s_data_array *output_lines;
	long newest_output_line_index;
	long oldest_output_line_index;
	terminal_gets_state *input_state;
	bool insertion_point_visible;
	real insertion_point_toggle_timer;
};

/* ---------- prototypes */

bool terminal_update_input(real dt); // static, not matched yet
void terminal_update_output(real dt); // static, not matched yet
void terminal_remove_line(long line_index);

/* ---------- globals */

static s_terminal_globals terminal_globals;

/* ---------- code */

void terminal_output_to_console(bool console_output)
{
	terminal_globals.console_output = console_output;
}

void terminal_clear(void)
{
	if (terminal_globals.initialized)
	{
		terminal_globals.newest_output_line_index = NONE;
		terminal_globals.oldest_output_line_index = NONE;
		data_delete_all(terminal_globals.output_lines);
	}
}

bool terminal_gets_active(void)
{
	return terminal_globals.input_state != NULL;
}

void terminal_gets_end(terminal_gets_state *state)
{
	if (state == terminal_globals.input_state)
	{
		terminal_globals.input_state = NULL;
	}
}

bool terminal_update(real dt)
{
	bool handled = false;

	if (terminal_globals.initialized)
	{
		handled = terminal_update_input(dt);
		if (!console_is_active())
		{
			terminal_update_output(dt);
		}
	}

	return handled;
}

void terminal_suppress_output(bool suppress_output)
{
	terminal_globals.suppress_output = suppress_output;
}

void terminal_remove_line(long line_index) // static, but nothing calls it yet
{
	output_line_datum *line = output_line_get(line_index);

	if (line->older_line_index != NONE)
	{
		output_line_get(line->older_line_index)->newer_line_index = line->newer_line_index;
	}
	else
	{
		terminal_globals.oldest_output_line_index = line->newer_line_index;
	}

	if (line->newer_line_index != NONE)
	{
		output_line_get(line->newer_line_index)->older_line_index = line->older_line_index;
	}
	else
	{
		terminal_globals.newest_output_line_index = line->older_line_index;
	}

	datum_delete(terminal_globals.output_lines, line_index);
}
