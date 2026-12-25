/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/user_interface_channel.h"
#include <stdlib.h>

/* ---------- public code */

void c_user_interface_channel::dispose()
{
	dispose_from_old_map();
}

void c_user_interface_channel::initialize_for_new_map()
{
}
