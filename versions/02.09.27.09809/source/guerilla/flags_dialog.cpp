/* ---------- headers */

#include "stdafx.h"
#include "guerilla/flags_dialog.h"
#include "guerilla/tag_information.h"
#include "tag_files/tag_group_editing.h"

/* ---------- constants */

enum
{
	MAXIMUM_VISIBLE_FLAGS = 16,
	MAXIMUM_FLAG_NAME_LENGTH = 64,
	MAXIMUM_FLAG_HELP_LENGTH = 256
};

/* ---------- message map */

IMPLEMENT_DYNCREATE(flags_dialog, field_dialog_named)

BEGIN_MESSAGE_MAP(flags_dialog, field_dialog)
	ON_CLBN_CHKCHANGE(IDC_FLAGS_LIST, SetModifiedFlag)
END_MESSAGE_MAP()

/* ---------- code */

bool flags_dialog::can_flag_be_modified(long flag_index)
{
	return IN_RANGE(flag_index, 0, ((flags_definition const*)field_info->field->definition)->count - 1) &&
		field_info->address &&
		can_be_modified() &&
		can_field_name_be_modified(((flags_definition const*)field_info->field->definition)->strings[flag_index]);
}

void flags_dialog::DoDataExchange(CDataExchange* data_exchange)
{
	field_dialog_named::DoDataExchange(data_exchange);

	DDX_Control(data_exchange, IDC_FLAGS_LIST, m_flags_list);

	CheckEnablement(data_exchange);

	if (!data_exchange->m_bSaveAndValidate)
	{
		m_flags_list.EnableWindow(TRUE);

		for (short flag_index = 0; flag_index < ((flags_definition const*)field_info->field->definition)->count; flag_index++)
		{
			m_flags_list.Enable(flag_index, can_flag_be_modified(flag_index));

			if (!field_info->address)
			{
				m_flags_list.SetCheck(flag_index, 0);
			}
		}
	}

	if (field_info->address)
	{
		unsigned long flags = tag_field_get_flags(field_info->field, field_info->address);

		for (short flag_index = 0; flag_index < ((flags_definition const*)field_info->field->definition)->count; flag_index++)
		{
			unsigned long flag = FLAG(flag_index);
			int checked = (flags & flag) != 0;

			if (data_exchange->m_bSaveAndValidate)
			{
				checked = m_flags_list.GetCheck(flag_index);

				if (can_flag_be_modified(flag_index))
				{
					if (checked)
					{
						flags |= flag;
					}
					else
					{
						flags &= ~flag;
					}
				}
			}
			else
			{
				m_flags_list.SetCheck(flag_index, checked);
			}
		}

		if (data_exchange->m_bSaveAndValidate)
		{
			tag_field_set_flags(field_info->field, field_info->address, flags);
		}
	}
}

flags_dialog::flags_dialog()
{
}

int flags_dialog::create(CWnd* parent, field_information* field_info)
{
	int result = 0;

	if (field_dialog_named::create(parent, IDD, field_info, field_info->field->type))
	{
		CRect rect;

		m_flags_list.GetWindowRect(&rect);
		m_flags_list.ScreenToClient(&rect);

		rect.top += 2;
		rect.bottom += 2;

		int height = rect.Height() - 4;

		for (short flag_index = 0; flag_index < ((flags_definition const*)this->field_info->field->definition)->count; flag_index++)
		{
			char name[MAXIMUM_FLAG_NAME_LENGTH + 1];
			char help[MAXIMUM_FLAG_HELP_LENGTH + 1];

			field_information::unpack_name_field(name, ((flags_definition const*)this->field_info->field->definition)->strings[flag_index], MAXIMUM_FLAG_NAME_LENGTH, NONE);
			m_flags_list.InsertString(flag_index, name);

			help[MAXIMUM_FLAG_HELP_LENGTH] = '\0';
			field_information::unpack_name_field(help, ((flags_definition const*)this->field_info->field->definition)->strings[flag_index], MAXIMUM_FLAG_HELP_LENGTH, '#');
			m_tool_tip->AddTool(&m_flags_list, help, &rect, 1);

			rect.top += height;
			rect.bottom += height;
		}

		UpdateData(FALSE);
		result = 1;
	}

	return result;
}

BOOL flags_dialog::OnInitDialog()
{
	CRect rect;
	CRect window_rect;

	field_dialog::OnInitDialog();

	int visible_flag_count = PIN(((flags_definition const*)field_info->field->definition)->count, 0, MAXIMUM_VISIBLE_FLAGS);

	m_flags_list.GetWindowRect(&rect);
	ScreenToClient(&rect);

	int height = rect.Height() - 4;

	rect.bottom = rect.top + (visible_flag_count ? visible_flag_count * height + 4 : 0);
	m_flags_list.MoveWindow(&rect);

	GetWindowRect(&window_rect);
	window_rect.bottom += (visible_flag_count - 1) * height;
	MoveWindow(&window_rect, FALSE);

	return TRUE;
}
