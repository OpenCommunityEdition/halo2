#ifndef __SHELL_H__
#define __SHELL_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

#define BUILD_NUMBER 1968
#define BUILD_STRING "02.05.03.1968"
#ifdef DEBUG
#define BUILD_CONFIGURATION "symbols"
#else
#define BUILD_CONFIGURATION "profile"
#endif

/* The original has __DATE__ and __TIME__ here: a file that uses this defines BUILD_TIME. */
#define BUILD_DATE "May  3 2003"
#define BUILD_VERSION_STRING "halo2  " BUILD_CONFIGURATION " xbox " BUILD_STRING "  " BUILD_DATE " " BUILD_TIME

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

unsigned char shell_initialize(void);
void shell_dispose(void);
unsigned char shell_application_is_paused(void);
void shell_application_pause(unsigned char paused);
long shell_application_type(void);
char const *shell_get_version(void);
long shell_application_type(void);

unsigned char shell_platform_initialize(void);
void shell_platform_verify(void);
void shell_platform_dispose(void);
void shell_screen_pause(unsigned char paused);
char *shell_get_command_line(void);
void shell_idle(void);

#endif // __SHELL_H__
