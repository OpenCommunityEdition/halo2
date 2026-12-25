/* ---------- headers */

#include "cseries/cseries.h"
#include "input/input.h"
#include "networking/online/online_account_xbox.h"

/* ---------- constants */

enum
{
	XONLINE_PASSCODE_DPAD_UP = 1,
	XONLINE_PASSCODE_DPAD_DOWN = 2,
	XONLINE_PASSCODE_DPAD_LEFT = 3,
	XONLINE_PASSCODE_DPAD_RIGHT = 4,
	XONLINE_PASSCODE_GAMEPAD_X = 5,
	XONLINE_PASSCODE_GAMEPAD_Y = 6,
	XONLINE_PASSCODE_GAMEPAD_LEFT_TRIGGER = 9,
	XONLINE_PASSCODE_GAMEPAD_RIGHT_TRIGGER = 10
};

/* ---------- types */

#pragma pack(push, 1)
#pragma pack(pop)

/* ---------- public code */

byte online_gamepad_button_to_passcode_byte(byte button)
{
	byte result;

	switch (button)
	{
	case _gamepad_analog_button_x:
		result = XONLINE_PASSCODE_GAMEPAD_X;
		break;
	case _gamepad_analog_button_y:
		result = XONLINE_PASSCODE_GAMEPAD_Y;
		break;
	case _gamepad_analog_button_left_trigger:
		result = XONLINE_PASSCODE_GAMEPAD_LEFT_TRIGGER;
		break;
	case _gamepad_analog_button_right_trigger:
		result = XONLINE_PASSCODE_GAMEPAD_RIGHT_TRIGGER;
		break;
	case _gamepad_binary_button_dpad_up:
		result = XONLINE_PASSCODE_DPAD_UP;
		break;
	case _gamepad_binary_button_dpad_down:
		result = XONLINE_PASSCODE_DPAD_DOWN;
		break;
	case _gamepad_binary_button_dpad_left:
		result = XONLINE_PASSCODE_DPAD_LEFT;
		break;
	case _gamepad_binary_button_dpad_right:
		result = XONLINE_PASSCODE_DPAD_RIGHT;
		break;
	default:
		result = 0;
		break;
	}

	return result;
}
