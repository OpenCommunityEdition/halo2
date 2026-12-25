/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/cseries_windows.h"
#include "game/game.h"
#include "game/game_time.h"
#include "input/haloautotest.h"
#include "input/input.h"
#include "input/input_abstraction.h"
#include "input/input_xbox.h"
#include "interface/user_interface_controller.h"
#include "main/console.h"
#include "test/xcr.h"

/* ---------- constants */

enum
{
	NUMBER_OF_VIRTUAL_CODES = 256,
	NUMBER_OF_ASCII_CODES = 128,
	MAXIMUM_BUFFERED_KEYSTROKES = 64,
	MAXIMUM_ELAPSED_MSEC = 100,
	KEY_REPEAT_DELAY = 500,
	KEY_REPEAT_INTERVAL = 100,
	GAMEPAD_STICK_DEAD_ZONE = 9000,
	ANALOG_BUTTON_DOWN = 64,
	ANALOG_BUTTON_UP = 32
};

/* ---------- types */

struct rumble_state
{
	word left_speed;
	word right_speed;
};

struct s_input_globals
{
	bool initialized;
	bool suppressed;
	bool feedback_suppressed;
	long last_milliseconds;
	word memory_unit_flags;
	char memory_unit_drive_letters[k_number_of_controller_memory_units];
	HANDLE gamepad_handles[k_number_of_controllers];
	gamepad_state gamepad_states[k_number_of_controllers];
	e_gamepad_type gamepad_types[k_number_of_controllers];
	gamepad_state suppressed_gamepad_state;
	rumble_state rumble_states[k_number_of_controllers];
	long memory_units_last_change_time;
	HANDLE keyboard_handle;
	short keyboard_port;
	byte key_frames[NUMBER_OF_KEYS];
	word key_msec[NUMBER_OF_KEYS];
	bool key_latches[NUMBER_OF_KEYS];
	short buffered_key_read_index;
	short buffered_key_write_index;
	key_stroke buffered_keys[MAXIMUM_BUFFERED_KEYSTROKES];
};

/* ---------- globals */

static s_input_globals input_globals;

/* ---------- code */

void input_activate(void)
{
}

void input_deactivate(void)
{
}

mouse_state const *input_get_mouse_state(void)
{
	return NULL;
}

void input_suppress(void)
{
	input_globals.suppressed = true;
}

void input_feedback_suppress(bool suppress)
{
	input_globals.feedback_suppressed = suppress;
}

byte input_mouse_button_ticks_down(short button_index)
{
	return 0;
}

void input_vertical_blank_interrupt(void)
{
}
