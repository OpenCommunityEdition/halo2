/* ---------- headers */

#include "stdafx.h"
#include "cseries/cseries.h"
#include "guerilla/guerilla_application.h"
#include "guerilla/remote_command_explanation_dialog.h"
#include "hs/hs_remote.h"

/* ---------- constants */

enum
{
	MAXIMUM_REMOTE_TEXT_LENGTH = 1024
};

/* ---------- message map */

IMPLEMENT_DYNCREATE(c_remote_command_explanation_dialog, c_remote_command_field_dialog)

BEGIN_MESSAGE_MAP(c_remote_command_explanation_dialog, CDialog)
	ON_BN_CLICKED(IDC_REMOTE_COMMAND_COPY_TEXT, OnCopyText)
	ON_BN_CLICKED(IDC_REMOTE_COMMAND_APPEND_TEXT, OnAppendText)
	ON_BN_CLICKED(IDC_REMOTE_COMMAND_EXECUTE, on_change)
END_MESSAGE_MAP()

/* ---------- code */

bool c_remote_command_explanation_dialog::create(tag_remote_command_view* view, c_hs_remote_command_field* field)
{
	if (c_remote_command_field_dialog::create(view, IDD, field))
	{
		m_title.SubclassWindow(GetDlgItem(IDC_EXPLANATION_TITLE)->GetSafeHwnd());
		m_explanation.SubclassWindow(GetDlgItem(IDC_EXPLANATION)->GetSafeHwnd());
		m_indent.SubclassWindow(GetDlgItem(IDC_BLOCK_INDENT)->GetSafeHwnd());

		CWnd* copy_button = GetDlgItem(IDC_REMOTE_COMMAND_COPY_TEXT);
		CWnd* append_button = GetDlgItem(IDC_REMOTE_COMMAND_APPEND_TEXT);
		CWnd* execute_button = GetDlgItem(IDC_REMOTE_COMMAND_EXECUTE);
		const char* title = field->get_name();
		const char* explanation = static_cast<const char*>(field->get_data(_hs_remote_type_explanation));
		bool has_title = title && *title;
		bool has_explanation = explanation && *explanation;

		m_title.SetWindowText(title);
		m_explanation.SetWindowText(explanation);

		CFont title_font;
		LOGFONT font_description;
		CRect window_rect;
		CRect indent_rect;
		CRect title_rect;
		CRect explanation_rect;
		CRect copy_rect;
		CRect append_rect;
		CRect execute_rect;

		GetWindowRect(&window_rect);
		m_indent.GetWindowRect(&indent_rect);
		m_title.GetWindowRect(&title_rect);
		m_explanation.GetWindowRect(&explanation_rect);
		copy_button->GetWindowRect(&copy_rect);
		ScreenToClient(&copy_rect);
		append_button->GetWindowRect(&append_rect);
		ScreenToClient(&append_rect);
		execute_button->GetWindowRect(&execute_rect);
		ScreenToClient(&execute_rect);

		CSize explanation_margin = CSize(window_rect.Size() - explanation_rect.Size());
		CPoint explanation_position = explanation_rect.TopLeft() - window_rect.TopLeft();

		if (!has_title)
		{
			explanation_position.y -= title_rect.Size().cy;
			explanation_margin.cy -= title_rect.Size().cy;
		}

		CSize indent_margin = CSize(window_rect.Size() - indent_rect.Size());
		short explanation_height = has_explanation ? m_explanation.get_preferred_height() : 0;
		short title_height = has_title ? title_rect.Size().cy : 0;
		short window_height = has_explanation ? explanation_margin.cy + explanation_height : explanation_margin.cy;

		copy_button->SetWindowPos(NULL, copy_rect.left, window_height - window_rect.Height() + copy_rect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_SHOWWINDOW);
		append_button->SetWindowPos(NULL, append_rect.left, window_height - window_rect.Height() + append_rect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_SHOWWINDOW);
		execute_button->SetWindowPos(NULL, execute_rect.left, window_height - window_rect.Height() + execute_rect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_SHOWWINDOW);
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
		m_indent.set_colors(GetSysColor(COLOR_3DLIGHT), GetSysColor(COLOR_3DDKSHADOW), GetSysColor(COLOR_3DHILIGHT));

		return true;
	}

	return false;
}

void c_remote_command_explanation_dialog::OnCopyText()
{
	CString command_text;

	m_field->get_string(command_text.GetBuffer(MAXIMUM_REMOTE_TEXT_LENGTH), MAXIMUM_REMOTE_TEXT_LENGTH);
	command_text.ReleaseBuffer();
	copy_text_to_clipboard(command_text);
}

void c_remote_command_explanation_dialog::OnAppendText()
{
	CString command_text;

	m_field->get_string(command_text.GetBuffer(MAXIMUM_REMOTE_TEXT_LENGTH), MAXIMUM_REMOTE_TEXT_LENGTH);
	command_text.ReleaseBuffer();

	CString total_command_text = get_text_from_clipboard();

	total_command_text += "\r\n";
	total_command_text += command_text;
	copy_text_to_clipboard(total_command_text);
}
