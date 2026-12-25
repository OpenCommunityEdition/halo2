#ifndef __TEXT_LIST_GRID_FIELD_EDITOR_H__
#define __TEXT_LIST_GRID_FIELD_EDITOR_H__
#pragma once

/* ---------- headers */

#include "guerilla/edit_grid_field_editor.h"

/* ---------- types */

class text_list_field_editor : public edit_grid_field_editor
{
public:
	text_list_field_editor() :
		m_active(false)
	{
	}

	virtual void start_editing(CGridCtrl* grid, const RECT& rectangle, long row, long column, field_information* field_info, edit_grid_ui_state* ui_state, edit_grid_visual_state* visual_state, unsigned int character);

	virtual bool active() const
	{
		return m_active;
	}

	virtual void end_editing(bool cancel)
	{
		m_active = false;
	}

private:
	bool m_active;
};

#endif // __TEXT_LIST_GRID_FIELD_EDITOR_H__
