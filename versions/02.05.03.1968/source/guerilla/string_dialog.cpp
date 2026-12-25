/* ---------- headers */

#include "stdafx.h"
#include "cseries/cseries.h"
#include "guerilla/string_dialog.h"
#include "guerilla/tag_information.h"
#include "tag_files/tag_groups.h"

/* ---------- message map */

IMPLEMENT_DYNCREATE(string_dialog, field_dialog_named)

BEGIN_MESSAGE_MAP(string_dialog, field_dialog)
	ON_EN_CHANGE(IDC_STRING_EDIT, SetModifiedFlag)
END_MESSAGE_MAP()

/* ---------- code */

string_dialog::string_dialog()
{
}

int string_dialog::create(CWnd* parent, field_information* field_info)
{
	return field_dialog_named::create(parent, string_dialog::IDD, field_info, _field_string);
}

void string_dialog::DoDataExchange(CDataExchange* data_exchange)
{
	field_dialog_named::DoDataExchange(data_exchange);
	DDX_Control(data_exchange, IDC_STRING_EDIT, m_edit);
	CheckEnablement(data_exchange);

	if (m_field_info->address)
	{
		CString string(static_cast<char*>(m_field_info->address));

		DDX_Text(data_exchange, IDC_STRING_EDIT, string);
		DDV_MaxChars(data_exchange, string, TAG_STRING_LENGTH);
		strcpy(static_cast<char*>(m_field_info->address), string);
	}
}
