/* ---------- headers */

#include "cseries/cseries.h"
#include "bink/bink_playback.h"
#include "cseries/cseries_windows.h"
#include "input/controllers.h"
#include "input/input_abstraction.h"

/* ---------- constants */

enum
{
	INPUT_DEVICE_ENUMERATION_TIME_MILLISECONDS = 2000
};

/* ---------- types */

struct _input_abstraction_globals
{
	gamepad_input_preferences player_controller_settings[k_number_of_controllers];
	game_input_state input_state[k_number_of_controllers];
	unsigned long device_enumeration_startup_timer;
	bool controller_available[k_number_of_controllers];
	bool initialized;
};

/* ---------- globals */

_input_abstraction_globals input_abstraction_globals;

/* ---------- public code */

void input_abstraction_reset_controller_detection_timer(void)
{
	input_abstraction_globals.device_enumeration_startup_timer = system_milliseconds();
}

void input_abstraction_update_device_changes(unsigned long device_change_flags)
{
	static unsigned long time_of_first_device_insertion = 0;

	if (input_abstraction_globals.initialized)
	{
		if (device_change_flags &&
			(system_milliseconds() - input_abstraction_globals.device_enumeration_startup_timer >= INPUT_DEVICE_ENUMERATION_TIME_MILLISECONDS ||
			(time_of_first_device_insertion && system_milliseconds() - time_of_first_device_insertion >= INPUT_DEVICE_ENUMERATION_TIME_MILLISECONDS)))
		{
			bink_playback_stop();
		}

		if (device_change_flags & DEVICES_REMOVED)
		{
			/* nothing happens when a device is removed */
		}

		if ((device_change_flags & DEVICES_INSERTED) && !time_of_first_device_insertion)
		{
			time_of_first_device_insertion = system_milliseconds();
		}
	}
}
