#ifndef __EDITOR_FOLDER_MENU_H__
#define __EDITOR_FOLDER_MENU_H__
#pragma once

/* ---------- types */

/* Commands of the main window that work on the whole scenario, with their accelerators. */
class c_editor_folder_menu : public CMessageFilter
{
public:
	c_editor_folder_menu(HWND window);
	~c_editor_folder_menu();

	/* Whether the command was one of the menu. */
	BOOL on_command(int id);

private:
	virtual BOOL PreTranslateMessage(MSG *message);

	HACCEL m_accelerators;
	HWND m_window;
};

#endif // __EDITOR_FOLDER_MENU_H__
