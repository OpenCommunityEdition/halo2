#ifndef __DIALOG_UTILITIES_H__
#define __DIALOG_UTILITIES_H__
#pragma once

/* ---------- types */

class c_dialog_control_list
{
public:
	c_dialog_control_list(const long* control_ids, long control_count) :
		m_control_ids(control_ids),
		m_control_count(control_count)
	{
	}

	void enable(CWnd* dialog) const;
	void disable(CWnd* dialog) const;
	void show(CWnd* dialog) const;
	void hide(CWnd* dialog) const;

private:
	const long* m_control_ids;
	long m_control_count;
};

/* ---------- prototypes */

void draw_combo_box_item(DRAWITEMSTRUCT* draw_item, const char* text);

#endif // __DIALOG_UTILITIES_H__
