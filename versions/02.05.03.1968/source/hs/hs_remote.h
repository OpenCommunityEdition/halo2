#ifndef __HS_REMOTE_H__
#define __HS_REMOTE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

/* runs an expression that came from the editor */
bool hs_process_remote_command(char const *expression);

#endif // __HS_REMOTE_H__
