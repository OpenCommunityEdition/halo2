/* ---------- headers */

#include "cseries/cseries.h"
#include "game/cheats.h"
#include "game/game.h"
#include "hs/hs.h"
#include "input/input.h"
#include "main/console.h"
#include <stdio.h>
#include <string.h>

/* ---------- constants */

enum
{
	MAXIMUM_CHEAT_STRING_LENGTH = 200,
	MAXIMUM_CHEAT_REFERENCES = 16
};

/* ---------- globals */

cheat_globals cheat;
static char cheat_strings[NUMBER_OF_GAMEPAD_BUTTONS][MAXIMUM_CHEAT_STRING_LENGTH];

/* ---------- code */

void cheats_initialize(void)
{
	csmemset(cheat_strings, 0, sizeof(cheat_strings));
}

void cheats_dispose(void)
{
}

void cheats_initialize_for_new_map(void)
{
	cheats_load();
}

void cheats_dispose_from_old_map(void)
{
}

bool cheats_process_gamepad(long user_index, gamepad_state const *gamepad)
{
	bool inhibit_input = false;

	if (cheat.controller_enabled && gamepad && user_index != NONE && !game_is_networked() && gamepad->button_frames[_gamepad_binary_button_back] > 0)
	{
		inhibit_input = true;

		for (long button_index = 0; button_index < NUMBER_OF_GAMEPAD_BUTTONS; button_index++)
		{
			if (cheat_strings[button_index][0] && gamepad->button_frames[button_index] == 1)
			{
				console_printf(cheat_strings[button_index]);

				if (!hs_compile_and_evaluate(cheat_strings[button_index], true))
				{
					cheat_strings[button_index][0] = '\0';
				}
			}
		}
	}

	return inhibit_input;
}

void cheats_load(void);
