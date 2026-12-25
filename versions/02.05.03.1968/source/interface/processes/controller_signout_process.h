#ifndef __CONTROLLER_SIGNOUT_PROCESS_H__
#define __CONTROLLER_SIGNOUT_PROCESS_H__
#pragma once

/* ---------- headers */

#include "interface/user_interface.h"

/* ---------- types */

class c_controller_sign_out_process;

/* ---------- prototypes/CONTROLLER_SIGNOUT_PROCESS.CPP */

c_controller_sign_out_process *initiate_controller_signout_process(e_screen_id, char);

#endif // __CONTROLLER_SIGNOUT_PROCESS_H__
