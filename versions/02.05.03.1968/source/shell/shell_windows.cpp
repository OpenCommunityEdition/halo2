/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_windows_debug.h"
#include "shell/shell.h"
#include "shell/shell_xbox.h"

/* ---------- globals */

window_data window_globals;
static char *shell_command_line;

/* ---------- code */

unsigned char shell_platform_initialize(void)
{
	runtime_debug_initialize();

	return true;
}

void shell_platform_dispose(void)
{
	runtime_debug_dispose();
}

char *shell_get_command_line(void)
{
	return shell_command_line;
}

void shell_platform_verify(void)
{
}
