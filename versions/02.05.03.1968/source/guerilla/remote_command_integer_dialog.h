#ifndef __REMOTE_COMMAND_INTEGER_DIALOG_H__
#define __REMOTE_COMMAND_INTEGER_DIALOG_H__
#pragma once

/* ---------- headers */

#include "guerilla/remote_command_field_dialog.h"

/* ---------- types */

class c_remote_command_integer_dialog : public c_remote_command_field_dialog
{
	DECLARE_DYNCREATE(c_remote_command_integer_dialog)

public:
	c_remote_command_integer_dialog();
	virtual ~c_remote_command_integer_dialog();

	virtual bool create(tag_remote_command_view* view, c_hs_remote_command_field* field);
	virtual bool size_recursive(tag_remote_command_view* view, CPoint* position);

	afx_msg void OnHScroll(UINT code, UINT position, CScrollBar* scroll_bar);

protected:
	virtual void DoDataExchange(CDataExchange* data_exchange);

	DECLARE_MESSAGE_MAP()

	long m_value;
	long const* m_bounds;
};

#endif // __REMOTE_COMMAND_INTEGER_DIALOG_H__
