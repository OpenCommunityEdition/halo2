#ifndef __CONSOLE_H__
#define __CONSOLE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "memory/static_arrays.h"

/* ---------- constants */

enum e_status_line_flags
{
	_status_line_blink_bit = 0,
	_status_line_inhibit_drawing_bit,
	_status_line_left_justify_bit,
	_status_line_draw_once_bit,
	k_status_line_flags_count
};

/* ---------- types */

struct status_line
{
	c_static_string<256> text;
	real_rgb_color color;
	real alpha;
	c_flags<e_status_line_flags, unsigned long, k_status_line_flags_count> flags;
	bool *in_use;
	status_line *prev;
	status_line *next;
};

/* ---------- prototypes */

void console_initialize(void);
void console_execute_initial_commands(void);
void console_dispose(void);
void console_initialize_for_new_map(void);
void console_open(void);
void console_close(void);
bool console_is_empty(void);
void console_update(real dt);
void console_clear(void);
void status_line_draw(void);
void console_printf(char const *format, ...);
void console_warning(char const *format, ...);
void status_lines_initialize(status_line *status_line, bool *flag, long count);
bool console_is_active(void);

/* ---------- globals */

extern bool *console_status_render;
extern bool console_dump_to_file;
extern bool console_dump_to_debug_display;
extern status_line *g_status_line_head;
extern status_line *g_status_line_tail;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct status_line;

void status_line_initialize(status_line *, bool *, long);

#endif // __CONSOLE_H__
