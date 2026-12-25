/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/data.h"
#include "sound/looping_sound_manager.h"

/* ---------- globals */

s_data_array *g_looping_sound_data;

/* ---------- code */

void looping_sound_dispose(void)
{
	if (g_looping_sound_data)
	{
		g_looping_sound_data = NULL;
	}
}
