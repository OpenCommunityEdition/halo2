#ifndef __HS_REMOTE_GLUE_H__
#define __HS_REMOTE_GLUE_H__
#pragma once

/* ---------- headers */

#include "hs/hs_remote.h"

/* ---------- types */

/* the remote commands of looping sounds: sound_looping_start, _stop, _set_scale and _set_alternate */
class c_hs_remote_sound_commands_commands
{
private:
	static const long internal_sound_commands_field_count;
	static const hs_remote_type x_field_types[];
};

#endif // __HS_REMOTE_GLUE_H__
