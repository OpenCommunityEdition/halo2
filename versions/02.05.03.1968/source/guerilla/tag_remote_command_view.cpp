/* ---------- headers */

#include "stdafx.h"
#include "guerilla/child_dialog_layout_manager.h"
#include "guerilla/tag_remote_command_view.h"

/* ---------- code */

bool tag_remote_command_view::commands_active()
{
	return m_commands_active;
}
