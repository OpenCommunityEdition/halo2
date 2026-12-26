/* ---------- headers */

#include "cseries/cseries.h"
#include "hs/remote/hs_remote_glue.h"

/* ---------- constants */

const long c_hs_remote_sound_commands_commands::internal_sound_commands_field_count = 12;

const hs_remote_type c_hs_remote_sound_commands_commands::x_field_types[] =
{
	_hs_remote_type_horizontal_layout,
		_hs_remote_type_real,
		_hs_remote_type_vertical_layout,
			_hs_remote_type_horizontal_layout,
				_hs_remote_type_command,
				_hs_remote_type_command,
				_hs_remote_type_command,
				_hs_remote_type_command,
			_hs_remote_type_end_layout,
			_hs_remote_type_bool,
		_hs_remote_type_end_layout,
	_hs_remote_type_end_layout
};
