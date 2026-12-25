#ifndef __SHELL_H__
#define __SHELL_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

#define BUILD_NUMBER 9656
#define BUILD_STRING "02.09.15.09656"
#ifdef DEBUG
#define BUILD_CONFIGURATION "symbols"
#else
#define BUILD_CONFIGURATION "profile"
#endif

/* The names are those of Halo 3. */
enum e_shell_tool_type
{
	_shell_tool_invalid = 0,
	_shell_tool_interactive,
	_shell_tool_command_line,
	k_shell_tool_count
};

enum e_shell_application_type
{
	_shell_application_tool = 0,
	_shell_application_editor,
	_shell_application_game,
	k_shell_application_count
};

/* ---------- prototypes */

#endif // __SHELL_H__
