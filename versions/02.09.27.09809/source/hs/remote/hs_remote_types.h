#ifndef __HS_REMOTE_TYPES_H__
#define __HS_REMOTE_TYPES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "hs/hs_remote.h"

/* ---------- constants */

#define HS_REMOTE_TYPES_H "..\\..\\source\\hs\\remote\\hs_remote_types.h"

/* the names are guesses */
enum
{
	_hs_remote_field_read_only_bit = 0,
	_hs_remote_field_constant_bit,
	_hs_remote_field_no_update_bit,
	_hs_remote_field_changed_after_update_bit,
	_hs_remote_field_unchanged_after_update_bit,
	_hs_remote_field_unknown5_bit,
	_hs_remote_field_update_on_change_bit,
	_hs_remote_field_unknown7_bit
};

/* what a control of a mixing board is: a hs_remote_type or one of these, which only change the layout. The names are guesses. */
enum
{
	_mixing_board_control_begin_horizontal = _hs_remote_type_explanation + 1,
	_mixing_board_control_begin_vertical,
	_mixing_board_control_end,
	_mixing_board_control_none
};

/* ---------- types */

class c_hs_remote_command;

/* A field with its name. The names of the class and of its members are guesses. */
class c_hs_remote_named_field : public c_hs_remote_command_field
{
public:
	__forceinline c_hs_remote_named_field(char const *name, unsigned long flags) :
		m_name(name),
		m_flags(flags)
	{
	}

	virtual char const *get_name()
	{
		return m_name;
	}

protected:
	char const *m_name;
	unsigned long m_flags;
};

/* A field with its value. The names of the class and of its members are guesses. */
class c_hs_remote_value_field : public c_hs_remote_named_field
{
public:
	__forceinline c_hs_remote_value_field(char const *name, unsigned long flags, hs_remote_type type) :
		c_hs_remote_named_field(name, flags),
		m_command(NULL),
		m_type(type),
		m_has_data(false)
	{
		initialize();
	}

	__forceinline c_hs_remote_value_field(char const *name, unsigned long flags, s_hs_remote_real_bounds const &bounds) :
		c_hs_remote_named_field(name, flags),
		m_command(NULL),
		m_type(_hs_remote_type_real),
		m_has_data(true)
	{
		m_data.real_bounds = bounds;
		initialize();

		set_real(bounds.initial_value);
	}

	__forceinline c_hs_remote_value_field(char const *name, unsigned long flags, s_hs_remote_long_bounds const &bounds) :
		c_hs_remote_named_field(name, flags),
		m_command(NULL),
		m_type(_hs_remote_type_long),
		m_has_data(true)
	{
		m_data.long_bounds = bounds;
		initialize();

		set_long(bounds.initial_value);
	}

	virtual ~c_hs_remote_value_field();

	virtual void update(bool active, bool *changed);
	virtual bool needs_connection();
	virtual void unknown_10(bool active);
	virtual void to_string(char *string, long string_size);
	virtual void get_string(char *string, long string_size);
	virtual bool unknown_24();
	virtual void unknown_28();
	virtual bool set_value(bool active, hs_remote_type type, void const *value);
	virtual void const *get_data(hs_remote_type type);

	/* sends the command with this field to the game */
	virtual bool send();

protected:
	void initialize();

	void set_real(real value)
	{
		set_value(false, _hs_remote_type_real, &value);
	}

	void set_long(long value)
	{
		set_value(false, _hs_remote_type_long, &value);
	}

	c_hs_remote_command *m_command;
	hs_remote_type m_type;
	union
	{
		void *string_value; /* a CString of ATL */
		bool bool_value;
		real real_value;
		long long_value;
		unsigned long color_value;
	} m_value;
	bool m_has_data;
	union
	{
		s_hs_remote_real_bounds real_bounds;
		s_hs_remote_long_bounds long_bounds;
		char const *explanation;
	} m_data;
};

/* A window of guerilla with a slider for each field. The names of the methods are guesses. */
class c_hs_remote_mixing_board
{
public:
	virtual ~c_hs_remote_mixing_board()
	{
	}

	virtual void unknown_4(long)
	{
	}

	virtual long get_control_count() = 0;
	virtual long get_control_type(long control_index) = 0;
	virtual c_hs_remote_command_field *get_control_field(long control_index) = 0;
};

#endif // __HS_REMOTE_TYPES_H__
