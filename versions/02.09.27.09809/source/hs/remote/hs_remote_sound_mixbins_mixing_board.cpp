/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/track_memory.h"
#include "hs/remote/hs_remote_types.h"
#include "memory/array.h"
#include "networking/tools/remote_command.h"

#include <algorithm>

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\hs\\remote\\hs_remote_sound_mixbins_mixing_board.cpp"

enum
{
	MAXIMUM_REMOTE_FIELD_EXPRESSION_LENGTH = 512,
	NUMBER_OF_MIXBINS = 32
};

/* ---------- types */

class c_sound_mixbin_headroom_field : public c_hs_remote_value_field
{
public:
	c_sound_mixbin_headroom_field(long mixbin_index, char const *name);

	virtual bool send();

private:
	long m_mixbin_index;
};

class c_sound_mixbins_mixing_board : public c_hs_remote_mixing_board
{
public:
	c_sound_mixbins_mixing_board();
	virtual ~c_sound_mixbins_mixing_board();

	virtual void unknown_4(long)
	{
	}

	virtual long get_control_count();
	virtual long get_control_type(long control_index);
	virtual c_hs_remote_command_field *get_control_field(long control_index);

private:
	array_template<c_hs_remote_command_field *> m_fields;
};

/* ---------- prototypes */

c_hs_remote_mixing_board *hs_remote_sound_mixbins_mixing_board_new();

static void delete_field(c_hs_remote_command_field *field);

/* ---------- globals */

static char const *mixbin_names[NUMBER_OF_MIXBINS] =
{
	"front_left",
	"front_right",
	"front_center",
	"low_frequency",
	"back_left",
	"back_right",
	"xtlk_front_left",
	"xtlk_front_right",
	"xtlk_back_left",
	"xtlk_back_right",
	"i3dl2",
	"fxsend_0",
	"fxsend_1",
	"fxsend_2",
	"fxsend_3",
	"fxsend_4",
	"fxsend_5",
	"fxsend_6",
	"fxsend_7",
	"fxsend_8",
	"fxsend_9",
	"fxsend_10",
	"fxsend_11",
	"fxsend_12",
	"fxsend_13",
	"fxsend_14",
	"fxsend_15",
	"fxsend_16",
	"fxsend_17",
	"fxsend_18",
	"fxsend_19",
	"submix"
};

static s_hs_remote_long_bounds mixbin_headroom_bounds = { 0, 0, 7, NONE };

/* ---------- public code */

long c_sound_mixbins_mixing_board::get_control_count()
{
	return m_fields.count + 3;
}

long c_sound_mixbins_mixing_board::get_control_type(long control_index)
{
	long type = _mixing_board_control_none;

	if (PIN(control_index, 0, m_fields.count - 1) == control_index)
	{
		type = _hs_remote_type_long;
	}

	return type;
}

c_hs_remote_command_field *c_sound_mixbins_mixing_board::get_control_field(long control_index)
{
	c_hs_remote_command_field *field = NULL;

	if (PIN(control_index, 0, m_fields.count - 1) == control_index)
	{
		field = m_fields.element(control_index);
	}

	return field;
}

/* deletes the fields */
c_sound_mixbins_mixing_board::~c_sound_mixbins_mixing_board()
{
	std::for_each(m_fields.begin(), m_fields.end(), delete_field);
	m_fields.clear();
}

c_sound_mixbin_headroom_field::c_sound_mixbin_headroom_field(long mixbin_index, char const *name) :
	c_hs_remote_value_field(name, FLAG(_hs_remote_field_read_only_bit), mixbin_headroom_bounds),
	m_mixbin_index(mixbin_index)
{
}

bool c_sound_mixbin_headroom_field::send()
{
	char expression[MAXIMUM_REMOTE_FIELD_EXPRESSION_LENGTH];
	long value;

	get_long(&value);

	return remote_hs_expression_send(csnzprintf(expression, sizeof(expression), "%s %d %d", "set_global_mixbin_headroom", m_mixbin_index, value));
}

c_sound_mixbins_mixing_board::c_sound_mixbins_mixing_board()
{
	for (long mixbin_index = 0; mixbin_index < NUMBER_OF_MIXBINS; mixbin_index++)
	{
		m_fields.new_element() = new c_sound_mixbin_headroom_field(mixbin_index, mixbin_names[mixbin_index]);
	}
}

c_hs_remote_mixing_board *hs_remote_sound_mixbins_mixing_board_new()
{
	return match_new(THIS_FILE, 148, c_sound_mixbins_mixing_board);
}

/* ---------- private code */

static void delete_field(c_hs_remote_command_field *field)
{
	delete field;
}
