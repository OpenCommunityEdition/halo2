#ifndef __TAG_REMOTE_COMMAND_VIEW_H__
#define __TAG_REMOTE_COMMAND_VIEW_H__
#pragma once

/* ---------- headers */

#include "guerilla/resource.h"
#include "memory/array.h"

/* ---------- types */

class c_hs_remote_tag_commands;
class c_remote_command_field_dialog;

/* The remote commands for a tag, or those that a c_hs_remote_command_document has opened, with a dialog for each of their fields. */
class tag_remote_command_view : public CFormView
{
	DECLARE_DYNCREATE(tag_remote_command_view)

public:
	enum
	{
		IDD = IDD_TAG_VIEW
	};

	virtual void OnInitialUpdate();
	virtual BOOL OnCmdMsg(UINT id, int code, void* extra, AFX_CMDHANDLERINFO* handler_info);

	void on_change(c_remote_command_field_dialog* dialog);
	bool commands_active();

protected:
	tag_remote_command_view();
	virtual ~tag_remote_command_view();

	/* The real name is not known. */
	virtual BOOL create_field_dialogs(CSize* size, CPoint* position);

	DECLARE_MESSAGE_MAP()

private:
	array_template<c_hs_remote_tag_commands*> m_boards;
	bool m_commands_active;
};

/* ---------- prototypes */

/* The real names of these are not known. They tell whether there are remote commands for the tags of a group, and create the boards with them. */
bool tag_group_has_remote_commands(unsigned long group_tag);
void hs_remote_boards_new_for_tag_group(unsigned long group_tag, array_template<c_hs_remote_tag_commands*>* boards);
void hs_remote_boards_new_for_name(char const* name, array_template<c_hs_remote_tag_commands*>* boards);

#endif // __TAG_REMOTE_COMMAND_VIEW_H__
