#ifndef __CSERIES_ERRORS_H__
#define __CSERIES_ERRORS_H__
#pragma once

/* ---------- headers */

#include "math/color_math.h"

/* ---------- constants */

/* The names are those of Halo 1, but the values rise with importance here: 0 leaves out the date, 1 only goes to the
   files, 2 is displayed and kept in the message buffer, 3 is displayed in red and written to disk at once. */
enum error_priority
{
	_error_immediate = 0,
	_error_delayed,
	_error_silent,
	_error_log,
	k_error_priority_count
};


/* ---------- types */

struct file_reference;

/* ---------- forward declarations */

union real_rgb_color;

/* ---------- prototypes */

void error(error_priority priority, char const *format, ...);

/* ---------- globals */

extern char const *k_debug_output_filename;
extern char const *k_full_debug_output_filename;

#endif // __CSERIES_ERRORS_H__
