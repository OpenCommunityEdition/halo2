/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/track_memory.h"
#include "hs/remote/hs_remote_types.h"
#include "memory/array.h"
#include "networking/tools/remote_command.h"
#include "sound/sound_classes.h"

#include <algorithm>

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\hs\\remote\\hs_remote_sound_mixing_board.cpp"

enum
{
	MAXIMUM_REMOTE_FIELD_EXPRESSION_LENGTH = 512
};

/* ---------- types */

class c_sound_class_gain_field : public c_hs_remote_value_field
{
public:
	c_sound_class_gain_field(long class_index, long fade_ticks);

	virtual bool send();

private:
	long m_class_index;

	/* the last argument of sound_class_set_gain_db */
	long m_fade_ticks;
};

class c_sound_mixing_board : public c_hs_remote_mixing_board
{
public:
	c_sound_mixing_board();
	virtual ~c_sound_mixing_board();

	virtual long get_control_count();
	virtual long get_control_type(long control_index);
	virtual c_hs_remote_command_field *get_control_field(long control_index);

private:
	/* no method uses it */
	c_hs_remote_value_field m_field;
	array_template<c_hs_remote_command_field *> m_fields;
};

/* ---------- prototypes */

c_hs_remote_mixing_board *hs_remote_sound_mixing_board_new();

static void delete_field(c_hs_remote_command_field *field);

/* ---------- globals */

static s_hs_remote_real_bounds sound_class_gain_bounds = { 0.0f, -64.0f, 0.0f, 640, 30 };

/* ---------- public code */

long c_sound_mixing_board::get_control_count()
{
	return 2 * m_fields.count + 2;
}

long c_sound_mixing_board::get_control_type(long control_index)
{
	long field_index = control_index - 1;

	if (IN_RANGE(control_index - 1, 0, m_fields.count - 1))
	{
		return _hs_remote_type_real;
	}

	if (control_index == 0)
	{
		return _mixing_board_control_begin_vertical;
	}

	return control_index == m_fields.count ? _mixing_board_control_end : _mixing_board_control_none;
}

c_hs_remote_command_field *c_sound_mixing_board::get_control_field(long control_index)
{
	c_hs_remote_command_field *field = NULL;
	long field_index = control_index - 1;

	if (IN_RANGE(control_index - 1, 0, m_fields.count - 1))
	{
		field = m_fields.element(field_index);
	}

	return field;
}

c_sound_class_gain_field::c_sound_class_gain_field(long class_index, long fade_ticks) :
	c_hs_remote_value_field(sound_class_names[class_index], FLAG(_hs_remote_field_read_only_bit), sound_class_gain_bounds),
	m_class_index(class_index),
	m_fade_ticks(fade_ticks)
{
}

bool c_sound_class_gain_field::send()
{
	char expression[MAXIMUM_REMOTE_FIELD_EXPRESSION_LENGTH];
	real value;

	get_real(&value);

	return remote_hs_expression_send(csnzprintf(expression, sizeof(expression), "%s \"%s\" %f %d", "sound_class_set_gain_db", sound_class_names[m_class_index], value, m_fade_ticks));
}

c_sound_mixing_board::c_sound_mixing_board() :
	m_field(NULL, FLAG(_hs_remote_field_unknown5_bit), _hs_remote_type_long)
{
	for (long class_index = 0; class_index < NUMBER_OF_SOUND_CLASSES; class_index++)
	{
		if (sound_class_names[class_index][0])
		{
			m_fields.new_element() = new c_sound_class_gain_field(class_index, 0);
		}
	}
}

/* deletes the fields */
c_sound_mixing_board::~c_sound_mixing_board()
{
	std::for_each(m_fields.begin(), m_fields.end(), delete_field);
	m_fields.clear();
}

c_hs_remote_mixing_board *hs_remote_sound_mixing_board_new()
{
	return match_new(THIS_FILE, 133, c_sound_mixing_board);
}

/* ---------- private code */

static void delete_field(c_hs_remote_command_field *field)
{
	delete field;
}
