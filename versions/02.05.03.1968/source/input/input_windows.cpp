/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_platform.h"
#include "input/input.h"
#include "input/input_xbox.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\input\\input_windows.cpp"

enum
{
	NUMBER_OF_VIRTUAL_CODES = 256,
	NUMBER_OF_ASCII_CODES = 128,
	MAXIMUM_BUFFERED_KEYSTROKES = 64
};

/* ---------- forward declarations */

struct IDirectInput8A;
struct IDirectInputDevice8A;

/* ---------- types */

struct s_input_globals
{
	bool active;
	bool suppressed;
	IDirectInput8A *direct_input;
	byte key_ticks[NUMBER_OF_KEYS];
	short buffered_key_read_index;
	short buffered_key_write_index;
	key_stroke buffered_keys[MAXIMUM_BUFFERED_KEYSTROKES];
	IDirectInputDevice8A *mouse_device;
	long unknown_178;
	mouse_state mouse;
	mouse_state suppressed_mouse;
	IDirectInputDevice8A *gamepad_devices[k_number_of_controllers];
	gamepad_state gamepad_states[k_number_of_controllers];
	gamepad_state suppressed_gamepad_state;
};

/* ---------- globals */

extern byte const key_to_virtual_table[NUMBER_OF_KEYS] =
{
	VK_ESCAPE,
	VK_F1,
	VK_F2,
	VK_F3,
	VK_F4,
	VK_F5,
	VK_F6,
	VK_F7,
	VK_F8,
	VK_F9,
	VK_F10,
	VK_F11,
	VK_F12,
	VK_F13,
	VK_F14,
	VK_F15,
	VK_OEM_3,
	'1',
	'2',
	'3',
	'4',
	'5',
	'6',
	'7',
	'8',
	'9',
	'0',
	VK_OEM_MINUS,
	VK_OEM_PLUS,
	VK_BACK,
	VK_TAB,
	'Q',
	'W',
	'E',
	'R',
	'T',
	'Y',
	'U',
	'I',
	'O',
	'P',
	VK_OEM_4,
	VK_OEM_6,
	VK_OEM_5,
	VK_CAPITAL,
	'A',
	'S',
	'D',
	'F',
	'G',
	'H',
	'J',
	'K',
	'L',
	VK_OEM_1,
	VK_OEM_7,
	VK_RETURN,
	VK_LSHIFT,
	'Z',
	'X',
	'C',
	'V',
	'B',
	'N',
	'M',
	VK_OEM_COMMA,
	VK_OEM_PERIOD,
	VK_OEM_2,
	VK_RSHIFT,
	VK_LCONTROL,
	VK_LWIN,
	VK_LMENU,
	VK_SPACE,
	VK_RMENU,
	VK_RWIN,
	VK_APPS,
	VK_RCONTROL,
	VK_UP,
	VK_DOWN,
	VK_LEFT,
	VK_RIGHT,
	VK_INSERT,
	VK_HOME,
	VK_PRIOR,
	VK_DELETE,
	VK_END,
	VK_NEXT,
	VK_NUMLOCK,
	VK_DIVIDE,
	VK_MULTIPLY,
	VK_NUMPAD0,
	VK_NUMPAD1,
	VK_NUMPAD2,
	VK_NUMPAD3,
	VK_NUMPAD4,
	VK_NUMPAD5,
	VK_NUMPAD6,
	VK_NUMPAD7,
	VK_NUMPAD8,
	VK_NUMPAD9,
	VK_SUBTRACT,
	VK_ADD,
	VK_RETURN,
	VK_DECIMAL
};

extern short const virtual_to_key_table[NUMBER_OF_VIRTUAL_CODES] =
{
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	_key_backspace,
	_key_tab,
	NONE,
	NONE,
	NONE,
	_key_return,
	NONE,
	NONE,
	_key_shift,
	_key_control,
	_key_left_alt,
	_key_pause,
	_key_caps_lock,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	_key_escape,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	_key_page_up,
	_key_page_down,
	_key_end,
	_key_home,
	_key_left_arrow,
	_key_up_arrow,
	_key_right_arrow,
	_key_down_arrow,
	NONE,
	NONE,
	NONE,
	NONE,
	_key_insert,
	_key_delete,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	_key_left_windows,
	_key_right_windows,
	_key_menu,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	_key_f1,
	_key_f2,
	_key_f3,
	_key_f4,
	_key_f5,
	_key_f6,
	_key_f7,
	_key_f8,
	_key_f9,
	_key_f10,
	_key_f11,
	_key_f12,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	_keypad_num_lock,
	_key_scroll_lock,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE
};

extern short const ascii_to_key_table[NUMBER_OF_ASCII_CODES] =
{
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	NONE,
	_key_space,
	_key_1,
	_key_apostrophe,
	_key_3,
	_key_4,
	_key_5,
	_key_7,
	_key_apostrophe,
	_key_9,
	_key_0,
	_key_8,
	_key_equal,
	_key_comma,
	_key_dash,
	_key_period,
	_key_forwardslash,
	_key_0,
	_key_1,
	_key_2,
	_key_3,
	_key_4,
	_key_5,
	_key_6,
	_key_7,
	_key_8,
	_key_9,
	_key_semicolon,
	_key_semicolon,
	_key_comma,
	_key_equal,
	_key_period,
	_key_forwardslash,
	_key_2,
	_key_a,
	_key_b,
	_key_c,
	_key_d,
	_key_e,
	_key_f,
	_key_g,
	_key_h,
	_key_i,
	_key_j,
	_key_k,
	_key_l,
	_key_m,
	_key_n,
	_key_o,
	_key_p,
	_key_q,
	_key_r,
	_key_s,
	_key_t,
	_key_u,
	_key_v,
	_key_w,
	_key_x,
	_key_y,
	_key_z,
	_key_left_bracket,
	_key_backslash,
	_key_right_bracket,
	_key_6,
	_key_dash,
	_key_backquote,
	_key_a,
	_key_b,
	_key_c,
	_key_d,
	_key_e,
	_key_f,
	_key_g,
	_key_h,
	_key_i,
	_key_j,
	_key_k,
	_key_l,
	_key_m,
	_key_n,
	_key_o,
	_key_p,
	_key_q,
	_key_r,
	_key_s,
	_key_t,
	_key_u,
	_key_v,
	_key_w,
	_key_x,
	_key_y,
	_key_z,
	_key_left_bracket,
	_key_backslash,
	_key_right_bracket,
	_key_backquote,
	_key_delete
};

static s_input_globals input_globals;

bool g_display_rumble_status_lines;
long g_simulated_controller_index;

/* ---------- public code */

void input_flush(void)
{
	csmemset(input_globals.key_ticks, 0, sizeof(input_globals.key_ticks));
	input_globals.buffered_key_read_index = 0;
	input_globals.buffered_key_write_index = 0;
	/* an original bug: this is the number of keys, not their size */
	csmemset(input_globals.buffered_keys, 0, MAXIMUM_BUFFERED_KEYSTROKES);
	csmemset(&input_globals.mouse, 0, sizeof(input_globals.mouse));
	csmemset(input_globals.gamepad_states, 0, sizeof(input_globals.gamepad_states));
}

byte input_key_ticks_down(short key_code)
{
	byte down = 0;

	if (!input_globals.suppressed)
	{
		switch (key_code)
		{
		case _key_shift:
			down = MAX(input_globals.key_ticks[_key_left_shift], input_globals.key_ticks[_key_right_shift]);
			break;
		case _key_control:
			down = MAX(input_globals.key_ticks[_key_left_control], input_globals.key_ticks[_key_right_control]);
			break;
		case _key_windows:
			down = MAX(input_globals.key_ticks[_key_left_windows], input_globals.key_ticks[_key_right_windows]);
			break;
		case _key_alt:
			down = MAX(input_globals.key_ticks[_key_left_alt], input_globals.key_ticks[_key_right_alt]);
			break;
		default:
			match_assert(THIS_FILE, 383, key_code>=0 && key_code<NUMBER_OF_KEYS);
			down = input_globals.key_ticks[key_code];
			break;
		}
	}

	return down;
}

mouse_state const *input_get_mouse_state(void)
{
	mouse_state const *mouse = NULL;

	if (input_globals.mouse_device)
	{
		if (input_globals.suppressed)
		{
			mouse = &input_globals.suppressed_mouse;
		}
		else
		{
			mouse = &input_globals.mouse;
		}
	}

	return mouse;
}

bool input_has_gamepad(short gamepad_index)
{
	match_assert(THIS_FILE, 503, gamepad_index>=0 && gamepad_index<k_number_of_controllers);

	return input_globals.gamepad_devices[gamepad_index] != NULL;
}

gamepad_state const *input_get_gamepad_state(short gamepad_index)
{
	gamepad_state const *gamepad = NULL;

	match_assert(THIS_FILE, 513, gamepad_index>=0 && gamepad_index<k_number_of_controllers);

	if (input_globals.gamepad_devices[gamepad_index])
	{
		if (input_globals.suppressed)
		{
			gamepad = &input_globals.suppressed_gamepad_state;
		}
		else
		{
			gamepad = &input_globals.gamepad_states[gamepad_index];
		}
	}

	return gamepad;
}

bool input_gamepad_has_memory_unit(e_memory_unit memory_unit, char *drive_letter)
{
	match_assert(THIS_FILE, 534, drive_letter!=NULL);

	*drive_letter = memory_unit == _memory_unit_hard_drive ? 'C' : 0;

	return memory_unit == _memory_unit_hard_drive;
}

void input_clear_all_rumblers(void)
{
}

void input_feedback_suppress(bool suppress)
{
}

void input_set_gamepad_rumbler_state(short gamepad_index, word left_speed, word right_speed)
{
}
