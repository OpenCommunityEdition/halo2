/* ---------- headers */

#include "cseries/cseries.h"
#include "input/input.h"
#include "interface/terminal.h"
#include "main/console.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* ---------- constants */

enum
{
	_console_key = _key_backquote,

	MAXIMUM_CONSOLE_LINE_LENGTH = 255,
	MAXIMUM_NUMBER_OF_PREVIOUS_COMMANDS = 8,

	MAXIMUM_COMPLETION_ITEMS = 256,
	MAXIMUM_UNCOLUMNIZED_COMPLETION_ITEMS = 16,
	NUMBER_OF_COMPLETION_COLUMNS = 4,

	NUMBER_OF_STATUS_STRINGS = 20,
	MAXIMUM_FULL_SIZE_STATUS_LINES = 10
};

/* ---------- types */

struct s_console_globals
{
	bool active;
	bool status_render;
	real open_timeout_seconds;
	terminal_gets_state input_state;
	char previous_commands[MAXIMUM_NUMBER_OF_PREVIOUS_COMMANDS][MAXIMUM_CONSOLE_LINE_LENGTH];
	short previous_command_count;
	short newest_previous_command_index;
	short selected_previous_command_index;
};

/* ---------- prototypes */

char *console_get_token(void);

/* ---------- globals */

static s_console_globals console_globals;

/* ---------- code */

void console_initialize_for_new_map(void)
{
}

void console_clear(void)
{
	terminal_clear();
}

char *console_get_token(void) // static, but nothing calls it yet
{
	char *result = console_globals.input_state.result;
	char *last_space = strrchr(result, ' ') + 1;
	char *last_paren = strrchr(result, '(') + 1;
	char *last_quote = strrchr(result, '"') + 1;

	result = MAX(result, last_space);
	result = MAX(result, last_paren);
	result = MAX(result, last_quote);

	return result;
}
