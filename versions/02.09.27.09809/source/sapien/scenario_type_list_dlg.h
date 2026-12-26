#ifndef __SCENARIO_TYPE_LIST_DLG_H__
#define __SCENARIO_TYPE_LIST_DLG_H__
#pragma once

/* ---------- headers */

#include "ai/styles.h"
#include "creatures/creature_definitions.h"
#include "decorators/decorators.h"
#include "effects/decal_definitions.h"
#include "devices/device_controls.h"
#include "devices/device_machines.h"
#include "items/equipment.h"
#include "objects/crate_definitions.h"
#include "objects/scenery_definitions.h"
#include "sapien/editor.h"
#include "sapien/editor_facade_interface.h"
#include "sapien/type_list_dlg.h"
#include "sapien/type_list_interface.h"
#include "scenario/scenario.h"
#include "sound/sound_scenery.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

/* The numbers of the resources. */
enum
{
	_scenario_type_list_dialog = 20005,

	_scenario_type_list_classes = 1017,
	_scenario_type_list_frame = 1018,
};

/* An old kind of tag that is only left in the palette of the scenario. */
#define DETAIL_OBJECT_COLLECTION_DEFINITION_TAG 'dobc'

enum
{
	k_scenario_type_list_count = 17,
	k_scenario_type_list_class_height = 34,
};

/* ---------- types */

/* The dialog with all palettes of the scenario: a page for each, of which it shows the one chosen in the combo box. */
class CScenarioTypeListDlg : public CDialogImpl<CScenarioTypeListDlg>, public CMessageFilter, public type_list_interface
{
public:
	enum
	{
		IDD = _scenario_type_list_dialog
	};

	CScenarioTypeListDlg() :
		initialized(false),
		active_palette(NONE)
	{
	}

	virtual void set_active_palette(unsigned long group_tag)
	{
		active_palette = group_tag;
	}

	virtual BOOL PreTranslateMessage(MSG *pMsg)
	{
		return IsDialogMessage(pMsg);
	}

	BEGIN_MSG_MAP(CScenarioTypeListDlg)
		MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
		COMMAND_ID_HANDLER(IDOK, OnCloseCmd)
		COMMAND_ID_HANDLER(IDCANCEL, OnCloseCmd)
		COMMAND_HANDLER(_scenario_type_list_classes, CBN_SELCHANGE, OnTypeClassChanged)
		MESSAGE_HANDLER(WM_MOVING, OnMoving)
		MESSAGE_HANDLER(WM_MOVE, OnMove)
	END_MSG_MAP()

	/* Works out where the lists are on the screen, but does nothing with it. */
	LRESULT OnMove(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
	{
		if (initialized)
		{
			CRect window_rect;
			CRect client_rect;

			GetWindowRect(&window_rect);
			window_rect.top += list_offset;
			GetClientRect(&client_rect);
			ClientToScreen(&client_rect);
			client_rect.top = window_rect.top;
		}

		return TRUE;
	}

	LRESULT OnMoving(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
	{
		CRect client_rect;

		GetClientRect(&client_rect);

		return TRUE;
	}

	LRESULT OnTypeClassChanged(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL &bHandled)
	{
		CComboBox classes = GetDlgItem(_scenario_type_list_classes);
		int selected_index = classes.GetCurSel();

		for (int i = 0; i < NUMBEROF(type_lists); i++)
		{
			type_lists[i].ShowWindow(i == selected_index ? SW_SHOW : SW_HIDE);
		}

		return TRUE;
	}

	LRESULT OnInitDialog(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
	{
		CRect list_rect;

		if (!editor_get_registry_binary("type_list_rect", &list_rect, sizeof(list_rect)))
		{
			CenterWindow(GetParent());
			GetWindowRect(&list_rect);
		}
		else
		{
			MoveWindow(&list_rect);
		}

		/* The pages go between the frame and the button. */
		{
			CWindow frame = GetDlgItem(_scenario_type_list_frame);
			CWindow ok_button = GetDlgItem(IDOK);
			CRect rect;

			GetClientRect(&list_rect);
			frame.GetWindowRect(&rect);
			ScreenToClient(&rect);
			list_offset = rect.top - list_rect.top;
			list_rect.top = rect.top;
			ok_button.GetWindowRect(&rect);
			ScreenToClient(&rect);
			list_rect.bottom = rect.top;
		}

		CMessageLoop *message_loop = _Module.GetMessageLoop();
		message_loop->AddMessageFilter(this);

		struct
		{
			tag_block *palette;
			unsigned long group_tag;
			char const *name;
		} types[k_scenario_type_list_count] =
		{
			{ &global_scenario_get()->scenery_palette, SCENERY_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->crate_palette, CRATE_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->creature_palette, CREATURE_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->vehicle_palette, VEHICLE_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->biped_palette, BIPED_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->equipment_palette, EQUIPMENT_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->weapon_palette, WEAPON_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->machine_palette, MACHINE_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->control_palette, CONTROL_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->sound_scenery_palette, SOUND_SCENERY_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->light_fixture_palette, LIGHT_FIXTURE_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->detail_object_collection_palette, DETAIL_OBJECT_COLLECTION_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->decal_palette, DECAL_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->ai_character_palette, CHARACTER_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->ai_style_palette, STYLE_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->lights_palette, LIGHT_DEFINITION_TAG, NULL },
			{ &global_scenario_get()->decorator_palette, DECORATOR_SET_DEFINITION_TAG, NULL },
		};
		CComboBox classes = GetDlgItem(_scenario_type_list_classes);
		int active_type = NONE;

		classes.ResetContent();

		for (int i = 0; i < NUMBEROF(types); i++)
		{
			if (types[i].group_tag != NONE)
			{
				types[i].name = tag_group_get(types[i].group_tag)->name;
			}

			classes.AddString(types[i].name);

			if (types[i].group_tag == active_palette)
			{
				match_warn("..\\..\\source\\sapien\\scenario_type_list_dlg.h", 170, active_type==NONE);
				classes.SetCurSel(i);
				active_type = i;
			}

			type_lists[i].initialize(*types[i].palette, types[i].name, types[i].group_tag, IDD_TYPE_LIST_EMBEDDED);
			type_lists[i].Create(*this, 0);
			type_lists[i].MoveWindow(&list_rect);
			type_lists[i].ShowWindow(i == active_type ? SW_SHOW : SW_HIDE);
		}

		if (active_type == NONE)
		{
			classes.SetCurSel(0);
			type_lists[0].ShowWindow(SW_SHOW);
		}

		/* Room for the list that drops down. */
		{
			int item_height = classes.GetItemHeight(0);
			CRect rect;

			classes.GetWindowRect(&rect);
			ScreenToClient(&rect);
			rect.bottom = rect.top + item_height * k_scenario_type_list_class_height;
			classes.MoveWindow(&rect);
		}

		initialized = true;

		return TRUE;
	}

	LRESULT OnCloseCmd(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL &bHandled)
	{
		CRect window_rect;

		GetWindowRect(&window_rect);
		editor_set_registry_data("type_list_rect", window_rect);

		for (int i = 0; i < NUMBEROF(type_lists); i++)
		{
			type_lists[i].OnCloseCmd(wNotifyCode, wID, hWndCtl, bHandled);
			type_lists[i].DestroyWindow();
		}

		_Module.GetMessageLoop()->RemoveMessageFilter(this);
		DestroyWindow();
		global_editor_facade->reset_views(true);

		return 0;
	}

private:
	CTypeListDlg type_lists[k_scenario_type_list_count];
	long list_offset;
	unsigned long active_palette;
	bool initialized;
};

#endif // __SCENARIO_TYPE_LIST_DLG_H__
