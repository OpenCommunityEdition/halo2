#ifndef __EDITOR_FOLDER_MENU_H__
#define __EDITOR_FOLDER_MENU_H__
#pragma once

/* ---------- types */

/* The menu of the main window with the folders of the scenario. */
class c_editor_folder_menu
{
public:
	c_editor_folder_menu(HWND window);
	~c_editor_folder_menu();

	/* Whether the command was one of the menu. */
	bool on_command(WORD id);

private:
	long unknown0[3];
};

#endif // __EDITOR_FOLDER_MENU_H__
