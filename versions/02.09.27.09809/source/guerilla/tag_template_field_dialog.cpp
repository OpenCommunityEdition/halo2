/* ---------- headers */

#include "stdafx.h"
#include "guerilla/tag_template_field_dialog.h"
#include "guerilla/guerilla_application.h"
#include "guerilla/tag_information.h"
#include "guerilla/tag_remote_command_builder.h"
#include "guerilla/tag_view.h"

/* ---------- message map */

IMPLEMENT_DYNCREATE(c_tag_template_field_dialog, field_dialog)

BEGIN_MESSAGE_MAP(c_tag_template_field_dialog, field_dialog)
	ON_BN_CLICKED(IDC_TAG_TEMPLATE_COLLAPSE, OnCollapse)
END_MESSAGE_MAP()

/* ---------- code */

void c_tag_template_field_dialog::DoDataExchange(CDataExchange* data_exchange)
{
	DDX_Control(data_exchange, IDC_TAG_TEMPLATE_TITLE, m_title);
	DDX_Control(data_exchange, IDC_TAG_TEMPLATE_VIEW, m_template_view);
	DDX_Control(data_exchange, IDC_TAG_TEMPLATE_TITLE_INDENT, m_title_indent);
	DDX_Control(data_exchange, IDC_TAG_TEMPLATE_BODY_INDENT, m_body_indent);
}

int c_tag_template_field_dialog::create(CWnd* parent, field_information* new_field_info)
{
	int result = field_dialog::create(parent, IDD, new_field_info, (short)new_field_info->field->type);

	if (result)
	{
		if (field_info->field->name)
		{
			char name[65];

			field_info->get_visible_name(name, 64);
			csstrnupr(name, sizeof(name));
			m_title.SetWindowText(name);
		}

		m_title.set_single_line(TRUE);
	}

	return result;
}

BOOL c_tag_template_field_dialog::OnInitDialog()
{
	return field_dialog::OnInitDialog();
}

bool c_tag_template_field_dialog::reset_field_info(field_information* new_field_info)
{
	bool result = field_dialog::reset_field_info(new_field_info);

	m_grid->set_template_block_offset(tag_remote_command_get_field_offset(field_info));
	refresh();

	return result;
}

void c_tag_template_field_dialog::set_modified(bool modified)
{
	if (modified)
	{
		SetModifiedFlag();
	}
}

BOOL c_tag_template_field_dialog::PreTranslateMessage(MSG* message)
{
	HWND grid_window = NULL;
	edit_grid* grid = m_grid;

	if (grid)
	{
		CWnd* window = grid->get_window();

		if (window)
		{
			grid_window = window->m_hWnd;
		}
	}

	BOOL result;

	if (message->message == WM_KEYDOWN && message->wParam == VK_RETURN && grid_window && grid_window == message->hwnd)
	{
		TranslateMessage(message);
		DispatchMessage(message);
		result = TRUE;
	}
	else
	{
		result = field_dialog::PreTranslateMessage(message);
	}

	return result;
}

int c_tag_template_field_dialog::size_recursive(tag_view_interface* view, CPoint* position)
{
	CRect view_rect;
	CRect grid_rect;
	CRect window_rect;
	CRect title_rect;
	CRect body_rect;

	GetDlgItem(IDC_TAG_TEMPLATE_VIEW)->GetWindowRect(&view_rect);
	ScreenToClient(&view_rect);

	m_grid_height = m_grid->get_width();

	CWnd* grid_window = m_grid->get_window();

	grid_window->GetWindowRect(&grid_rect);
	ScreenToClient(&grid_rect);

	CSize grid_size(grid_rect.Width(), m_grid_height);

	GetWindowRect(&window_rect);
	m_title_indent.GetWindowRect(&title_rect);
	m_body_indent.GetWindowRect(&body_rect);
	m_body_indent.set_draw_top_line(FALSE);

	CSize border_size;

	border_size.cx = window_rect.Size().cx - title_rect.Size().cx;
	border_size.cy = window_rect.Size().cy - body_rect.Size().cy - title_rect.Size().cy;

	CSize extra_size;

	extra_size.cx = title_rect.Size().cx - view_rect.Size().cx;
	extra_size.cy = body_rect.Size().cy - view_rect.Size().cy;

	m_title_indent.SetWindowPos(NULL, 0, 0, MAX(grid_size.cx + extra_size.cx, title_rect.Size().cx), title_rect.Size().cy, SWP_NOMOVE | SWP_NOZORDER);
	m_body_indent.SetWindowPos(NULL, 0, 0, body_rect.Size().cx, grid_size.cy + extra_size.cy, SWP_NOMOVE | SWP_NOZORDER);

	m_title_indent.GetWindowRect(&title_rect);
	m_body_indent.GetWindowRect(&body_rect);

	SetWindowPos(NULL, position->x, position->y, MAX(title_rect.Size().cx + border_size.cx, window_rect.Size().cx), title_rect.Size().cy + body_rect.Size().cy + border_size.cy, SWP_NOZORDER | SWP_SHOWWINDOW);

	if (m_color)
	{
		m_body_indent.set_colors(m_color, GetSysColor(COLOR_3DDKSHADOW), GetSysColor(COLOR_3DHILIGHT));
		m_title_indent.set_colors(m_color, GetSysColor(COLOR_3DDKSHADOW), GetSysColor(COLOR_3DHILIGHT));
	}

	{
		CRect rect;

		GetWindowRect(&rect);
		m_expanded_size = rect.Size();
		m_collapsed_size.cx = m_expanded_size.cx;
		m_collapsed_size.cy = view_rect.top;

		GetClientRect(&rect);
		grid_window->SetWindowPos(NULL, grid_rect.left, grid_rect.top, MAX(title_rect.Size().cx + border_size.cx, window_rect.Size().cx) - grid_rect.left - 2, grid_size.cy, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
	}

	return TRUE;
}

void c_tag_template_field_dialog::initialize_everything()
{
}

void c_tag_template_field_dialog::open_block(boost::shared_ptr<tag_block_path> path, bool new_window)
{
	return;
}

void c_tag_template_field_dialog::refresh()
{
	if (m_grid)
	{
		long grid_height = m_grid->get_width();

		if (m_grid_height != grid_height)
		{
			long height_change = grid_height - m_grid_height;
			CSize old_size = m_expanded_size;

			m_expanded_size.cy += height_change;
			m_grid_height = grid_height;
			m_field_parent->on_child_size_change(this, old_size, m_expanded_size);

			CWnd* windows[] = { this, &m_body_indent, m_grid->get_window() };

			for (unsigned long window_index = 0; window_index < NUMBEROF(windows); window_index++)
			{
				CWnd* window = windows[window_index];
				CRect rect;

				window->GetWindowRect(&rect);
				window->SetWindowPos(NULL, 0, 0, rect.Width(), rect.Height() + height_change, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
			}
		}
	}
}

void c_tag_template_field_dialog::set_document_name(const char* name)
{
}

bool c_tag_template_field_dialog::on_x_button_down(long button)
{
	return false;
}

void c_tag_template_field_dialog::close()
{
}

void c_tag_template_field_dialog::OnCollapse()
{
	CSize old_size;
	CSize new_size;

	bool was_expanded = m_expanded;

	m_expanded = !m_expanded;

	if (was_expanded)
	{
		SetWindowPos(NULL, 0, 0, m_collapsed_size.cx, m_collapsed_size.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOOWNERZORDER);
		old_size = m_expanded_size;
		new_size = m_collapsed_size;
	}
	else
	{
		SetWindowPos(NULL, 0, 0, m_expanded_size.cx, m_expanded_size.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOOWNERZORDER);
		old_size = m_collapsed_size;
		new_size = m_expanded_size;
	}

	GetDlgItem(IDC_TAG_TEMPLATE_COLLAPSE)->SetWindowText(m_expanded ? "-" : "+");
	m_field_parent->on_child_size_change(this, old_size, new_size);
}

c_tag_template_field_dialog::c_tag_template_field_dialog() :
	m_grid(NULL)
{
}

int c_tag_template_field_dialog::post_create_initialize(tag_view_interface* view)
{
	bool result = false;
	CWnd* template_view = GetDlgItem(IDC_TAG_TEMPLATE_VIEW);
	CRect window_rect;

	GetWindowRect(&window_rect);

	CRect view_rect;
	LOGFONT log_font;
	CFont font;

	GetFont()->GetLogFont(&log_font);
	log_font.lfWeight = FW_BOLD;
	font.CreateFontIndirect(&log_font);
	m_title.SetFont(&font);

	template_view->GetWindowRect(&view_rect);
	ScreenToClient(&view_rect);

	tag_information* tag_info = field_info->tag_info;
	CRect grid_rect(view_rect.TopLeft(), CSize(view_rect.Width(), 0));
	s_tag_grid_definition definition = { tag_info->get_group_tag(), (unsigned long)field_info->field->definition, true };

	m_tag_grid.reset(create_tag_edit_grid(this, grid_rect, this, 0, WS_CHILD | WS_VISIBLE | WS_HSCROLL | WS_VSCROLL, 0, &definition));

	if (m_tag_grid.get())
	{
		CString path = path_from_name_and_group(tag_info->get_name(), tag_info->get_group());

		m_tag_grid->open_tag(path);
		m_grid = dynamic_cast<edit_grid*>(m_tag_grid.get());
		result = true;
	}

	return result;
}
