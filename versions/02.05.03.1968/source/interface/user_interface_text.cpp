/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/user_interface_text.h"

/* ---------- globals */

static bool g_debug_frame_text_bounds;

/* ---------- public code */

c_user_interface_text::~c_user_interface_text(void)
{
}

void debug_frame_text_bounds(bool enable)
{
	g_debug_frame_text_bounds = enable;
}
