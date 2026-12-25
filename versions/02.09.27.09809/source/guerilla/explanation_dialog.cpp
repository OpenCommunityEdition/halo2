/* ---------- headers */

#include "stdafx.h"
#include "guerilla/explanation_dialog.h"
#include "guerilla/tag_information.h"

/* ---------- constants */

enum
{
	MAXIMUM_EXPLANATION_TITLE_LENGTH = 64
};

/* ---------- message map */

IMPLEMENT_DYNCREATE(explanation_dialog, field_dialog)

BEGIN_MESSAGE_MAP(explanation_dialog, field_dialog)
END_MESSAGE_MAP()

/* ---------- code */

explanation_dialog::explanation_dialog()
{
}

void explanation_dialog::DoDataExchange(CDataExchange* data_exchange)
{
	field_dialog::DoDataExchange(data_exchange);
	DDX_Control(data_exchange, IDC_EXPLANATION_TITLE, m_title);
	DDX_Control(data_exchange, IDC_EXPLANATION, m_explanation);
	DDX_Control(data_exchange, IDC_BLOCK_INDENT, m_indent);
	CheckEnablement(data_exchange);
}

int explanation_dialog::create(CWnd* parent, field_information* field_info)
{
	int result = FALSE;

	if (field_dialog::create(parent, explanation_dialog::IDD, field_info, _field_explanation))
	{
		if (this->field_info->field->definition)
		{
			char title[MAXIMUM_EXPLANATION_TITLE_LENGTH + 1];

			this->field_info->get_visible_name(title, MAXIMUM_EXPLANATION_TITLE_LENGTH);
			m_has_title = strlen(title) > 0;
			m_title.SetWindowText(title);

			m_has_explanation = strlen((const char*)this->field_info->field->definition) > 0;
			m_explanation.SetWindowText((const char*)this->field_info->field->definition);
		}

		result = TRUE;
	}

	return result;
}

int explanation_dialog::post_create_initialize(tag_view_interface* view)
{
	CFont title_font;
	LOGFONT font_description;
	CRect window_rect;
	CRect indent_rect;
	CRect title_rect;
	CRect explanation_rect;

	GetWindowRect(&window_rect);
	m_indent.GetWindowRect(&indent_rect);
	m_title.GetWindowRect(&title_rect);
	m_explanation.GetWindowRect(&explanation_rect);

	CSize explanation_margin;
	explanation_margin = window_rect.Size() - explanation_rect.Size();
	CPoint explanation_position = explanation_rect.TopLeft() - window_rect.TopLeft();

	if (!m_has_title)
	{
		explanation_position.y -= title_rect.Size().cy;
		explanation_margin.cy -= title_rect.Size().cy;
	}

	CSize indent_margin;
	indent_margin = window_rect.Size() - indent_rect.Size();
	long explanation_height = m_has_explanation ? m_explanation.get_preferred_height() : 0;
	long title_height = m_has_title ? title_rect.Size().cy : 0;
	long window_height = m_has_explanation ? explanation_margin.cy + explanation_height : explanation_margin.cy;

	SetWindowPos(NULL, 0, 0, window_rect.Size().cx, window_height, SWP_NOMOVE | SWP_NOZORDER | SWP_SHOWWINDOW);
	GetWindowRect(&window_rect);

	m_explanation.SetWindowPos(NULL, explanation_position.x, explanation_position.y, explanation_rect.Size().cx, explanation_height, SWP_NOZORDER | SWP_SHOWWINDOW);

	GetFont()->GetLogFont(&font_description);
	font_description.lfWeight = FW_BOLD;
	title_font.CreateFontIndirect(&font_description);
	m_title.SetFont(&title_font);
	m_title.set_single_line(TRUE);
	m_title.SetWindowPos(NULL, 0, 0, title_rect.Size().cx, title_height, SWP_NOMOVE | SWP_NOZORDER | SWP_SHOWWINDOW);

	m_indent.SetWindowPos(NULL, 0, 0, window_rect.Size().cx - indent_margin.cx, window_rect.Size().cy - indent_margin.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_SHOWWINDOW);
	m_indent.set_colors(m_color ? m_color : GetSysColor(COLOR_3DLIGHT), GetSysColor(COLOR_3DDKSHADOW), GetSysColor(COLOR_3DHILIGHT));

	return TRUE;
}
