#ifndef __HS_REMOTE_H__
#define __HS_REMOTE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

/* the names are guesses; the numbers are those that the dialogs of guerilla pass */
enum hs_remote_type
{
	_hs_remote_type_string = 0,
	_hs_remote_type_bool,
	_hs_remote_type_real,
	_hs_remote_type_long,
	_hs_remote_type_color,
	_hs_remote_type_command,
	_hs_remote_type_explanation
};

/* ---------- types */

struct s_hs_remote_real_bounds
{
	long unknown_0;
	real lower;
	real upper;
	long step_count;
	long page_size;
};

struct s_hs_remote_long_bounds
{
	long unknown_0;
	long lower;
	long upper;
	long page_size;
};

/* A parameter of a remote command, which a dialog of guerilla edits. No program shows what the methods with 'unknown' do. */
class c_hs_remote_command_field
{
public:
	virtual hs_remote_type get_type() = 0;
	virtual char const *get_name() = 0;
	virtual void update(bool active, bool *changed) = 0;
	virtual bool needs_connection() = 0;
	virtual void unknown_10() = 0;
	virtual void to_string(char *string, long string_size) = 0;
	virtual void get_string(char *string, long string_size) = 0;
	virtual void get_real(real *value) = 0;
	virtual void get_long(long *value) = 0;
	virtual void unknown_24() = 0;
	virtual void unknown_28() = 0;
	virtual bool set_value(bool active, hs_remote_type type, void const *value) = 0;

	/* the bounds of a number (NULL: none), the text of an explanation */
	virtual void const *get_data(hs_remote_type type) = 0;
};

/* ---------- prototypes */

/* sends the command with the values of its fields to the game */
bool hs_send_remote_command(char const *command, c_hs_remote_command_field **fields, long field_count);
bool hs_remote_command_name_valid(char const *name);

/* runs an expression that came from the editor */
bool hs_process_remote_command(char const *expression);

#endif // __HS_REMOTE_H__
