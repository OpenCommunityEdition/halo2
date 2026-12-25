#ifndef __SOUND_REMOTE_H__
#define __SOUND_REMOTE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

bool process_remote_sound_command(long sound_command, void const *command_data, long command_length);

#endif // __SOUND_REMOTE_H__
