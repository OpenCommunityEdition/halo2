#ifndef __TAG_REMOTE_COMMAND_VIEW_H__
#define __TAG_REMOTE_COMMAND_VIEW_H__
#pragma once

/* ---------- types */

class c_remote_command_field_dialog;

class tag_remote_command_view : public CFormView
{
	DECLARE_DYNCREATE(tag_remote_command_view)

public:
	void on_change(c_remote_command_field_dialog* dialog);
	bool commands_active();

private:
	long unknown_94;
	bool m_commands_active;
};

/* ---------- prototypes */

/* whether there are remote commands for the tags of this group (its real name is not known) */
bool tag_group_has_remote_commands(unsigned long group_tag);

#endif // __TAG_REMOTE_COMMAND_VIEW_H__
