/* ---------- headers */

#include "stdafx.h"
#include "cseries/cseries.h"
#include "guerilla/field_dialog.h"

#include "guerilla/resource.h"

/* ---------- globals */

bool field_dialog::expert_mode;

/* ---------- message map */

IMPLEMENT_DYNAMIC(field_dialog, CDialog)

BEGIN_MESSAGE_MAP(field_dialog, CDialog)
	ON_WM_PAINT()
END_MESSAGE_MAP()

/* ---------- code */

field_dialog_static_text::field_dialog_static_text() :
	format(DT_VCENTER | DT_SINGLELINE)
{
}

field_dialog_static_text::field_dialog_static_text(const field_dialog* dialog, const CWnd* window) :
	format(DT_VCENTER)
{
	window->GetWindowText(text);
	window->GetWindowRect(&rect);
	dialog->ScreenToClient(&rect);

	DWORD style = window->GetStyle();

	if (text.Find('\n') == -1)
	{
		format |= DT_SINGLELINE;
	}

	switch (style & SS_TYPEMASK)
	{
	case SS_LEFT:
		format |= DT_LEFT;
		break;
	case SS_CENTER:
		format |= DT_CENTER;
		break;
	case SS_RIGHT:
		format |= DT_RIGHT;
		break;
	case SS_SIMPLE:
	case SS_LEFTNOWORDWRAP:
		format |= DT_SINGLELINE;
		break;
	}
}

field_dialog::field_dialog() :
	m_next_field_dialog(NULL),
	m_field_parent(NULL)
{
	field_info = NULL;
	m_tool_tip = new CToolTipCtrl;
	m_created = FALSE;
	m_static_text_count = 0;
}

field_dialog::~field_dialog()
{
	delete m_tool_tip;
}

bool field_dialog::reset_field_info(field_information* field_info)
{
	this->field_info = field_info;
	update(FALSE);

	return true;
}

void field_dialog::set_field_parent(tag_view_interface* parent)
{
	m_field_parent = parent;
}

void field_dialog::postprocess()
{
}

int field_dialog::post_create_initialize(tag_view_interface* view)
{
	static char class_name[8];
	CWnd* next_window;

	for (CWnd* window = GetWindow(GW_CHILD); window; window = next_window)
	{
		next_window = window->GetNextWindow();
		GetClassName(window->GetSafeHwnd(), class_name, sizeof(class_name));

		if (!csstricmp(class_name, "Static"))
		{
			m_static_texts[m_static_text_count++] = field_dialog_static_text(this, window);
			window->DestroyWindow();
		}

	}

	return TRUE;
}

int field_dialog::size_recursive(tag_view_interface* view, CPoint* position)
{
	SetWindowPos(NULL, position->x, position->y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_SHOWWINDOW);

	return TRUE;
}

void field_dialog::DoDataExchange(CDataExchange* data_exchange)
{
	CDialog::DoDataExchange(data_exchange);
}

BOOL field_dialog::PreTranslateMessage(MSG* message)
{
	m_tool_tip->RelayEvent(message);

	HACCEL accelerators = LoadAccelerators(AfxGetApp()->m_hInstance, MAKEINTRESOURCE(IDR_FIELD_DIALOG));

	if (accelerators && TranslateAccelerator(m_hWnd, accelerators, message))
	{
		return TRUE;
	}

	return CDialog::PreTranslateMessage(message);
}

void field_dialog::OnEnable(BOOL enable)
{
	Invalidate();
}
