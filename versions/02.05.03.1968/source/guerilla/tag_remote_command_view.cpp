/* ---------- headers */

#include "stdafx.h"
#include "guerilla/child_dialog_layout_manager.h"
#include "guerilla/remote_command_field_dialog.h"
#include "guerilla/tag_remote_command_view.h"

/* ---------- code */

void tag_remote_command_view::on_change(c_remote_command_field_dialog* dialog)
{
	dialog->update(m_commands_active, &m_commands_active);
}

bool tag_remote_command_view::commands_active()
{
	return m_commands_active;
}
