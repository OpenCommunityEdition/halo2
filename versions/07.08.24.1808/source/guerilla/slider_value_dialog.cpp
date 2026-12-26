/* ---------- headers */

#include "stdafx.h"
#include "guerilla/slider_value_dialog.h"
#include "guerilla/tag_information.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#undef THIS_FILE
#define THIS_FILE ".\\slider_value_dialog.cpp"

/* ---------- message map */

#define new match_debug_new(13)
IMPLEMENT_DYNCREATE(slider_value_dialog, field_dialog_named)
#undef new

slider_value_dialog::slider_value_dialog()
{
}

BEGIN_MESSAGE_MAP(slider_value_dialog, field_dialog_named)
END_MESSAGE_MAP()

/* ---------- code */

void slider_value_dialog::DoDataExchange(CDataExchange* data_exchange)
{
	field_dialog_named::DoDataExchange(data_exchange);
}

int slider_value_dialog::create(CWnd* parent, field_information* field_info)
{
	return field_dialog_named::create(parent, IDD, field_info, field_info->field->type);
}
