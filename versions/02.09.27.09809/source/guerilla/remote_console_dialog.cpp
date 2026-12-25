/* ---------- headers */

#include "stdafx.h"

#include <xboxdbg.h>

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "guerilla/guerilla_application.h"
#include "guerilla/remote_console_dialog.h"
#include "guerilla/structured_resource.h"
#include "guerilla/structured_resource_windows.h"
#include "networking/tools/remote_command.h"

/* ---------- constants */

enum
{
	k_remote_console_port = 23,
	k_maximum_command_history = 31,
	k_minimum_remote_console_size = 64,
	k_remote_console_margin = 4
};

/* ---------- message map */

IMPLEMENT_DYNAMIC(c_remote_console_dialog, CDialog)

BEGIN_MESSAGE_MAP(c_remote_console_dialog, CDialog)
	ON_WM_SIZE()
	ON_WM_SIZING()
	ON_WM_CLOSE()
END_MESSAGE_MAP()

/* ---------- code */

c_remote_console_dialog::~c_remote_console_dialog()
{
}

bool c_remote_console_dialog::connect()
{
	bool xbox_connected = check_xbox_connection(m_choose_xbox);

	m_choose_xbox = false;

	if (xbox_connected && !m_connected && !m_connecting)
	{
		unsigned long address;

		if (DmGetAltAddress(&address) == XBDM_NOERR)
		{
			char address_string[256];

			csnzprintf(address_string, sizeof(address_string), "%d.%d.%d.%d", (address >> 24) & 0xff, (address >> 16) & 0xff, (address >> 8) & 0xff, address & 0xff);
			Connect(address_string, k_remote_console_port);
		}
	}

	return xbox_connected;
}

void c_remote_console_dialog::OnCancel()
{
	ShowWindow(SW_HIDE);
}

void c_remote_console_dialog::OnClose()
{
	OnCancel();
}

void c_remote_console_dialog::OnConnect(int error_code)
{
	m_connected = error_code == 0;
	m_connecting = false;
}

void c_remote_console_dialog::OnClose(int error_code)
{
	m_connected = false;
	m_connecting = false;
	m_choose_xbox = true;
}

c_remote_console_dialog::c_remote_console_dialog(CWnd* parent) :
	m_choose_xbox(false),
	m_connecting(false),
	m_connected(false)
{
	CHARFORMAT format;

	static_cast<CDialog*>(this)->Create(MAKEINTRESOURCE(IDD), parent);

	m_command_info.cbSize = sizeof(m_command_info);
	GetComboBoxInfo(m_command.m_hWnd, &m_command_info);

	format.cbSize = sizeof(format);
	m_output.SendMessage(EM_GETCHARFORMAT, SCF_DEFAULT, (LPARAM)&format);
	format.dwMask &= ~CFM_COLOR;
	csstrnzcpy(format.szFaceName, "courier", sizeof(format.szFaceName));
	m_output.SendMessage(EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&format);

	if (CAsyncSocket::Create(0, SOCK_STREAM, FD_READ | FD_WRITE | FD_OOB | FD_ACCEPT | FD_CONNECT | FD_CLOSE, NULL))
	{
		AsyncSelect(FD_READ | FD_WRITE | FD_OOB | FD_CONNECT | FD_CLOSE);
	}
}

void c_remote_console_dialog::DoDataExchange(CDataExchange* data_exchange)
{
	CDialog::DoDataExchange(data_exchange);
	DDX_Control(data_exchange, IDC_REMOTE_CONSOLE_OUTPUT, m_output);
	DDX_Control(data_exchange, IDC_REMOTE_CONSOLE_COMMAND, m_command);
	DDX_Control(data_exchange, IDC_REMOTE_CONSOLE_COMMAND_LABEL, m_command_label);
}

/* The output follows the new text unless something is selected or the user reads another part of it. */
void c_remote_console_dialog::print(char const* text)
{
	CSingleLock lock(&m_output_section, TRUE);
	CHARRANGE selection;
	CHARRANGE end = { -1, -2 };
	WORD selection_type = m_output.GetSelectionType();
	long text_length = m_output.GetWindowTextLength();

	m_output.GetSel(selection);
	m_output.SetSel(end);
	m_output.ReplaceSel(text);

	if (selection_type == SEL_EMPTY && (selection.cpMin == text_length || GetFocus()->GetSafeHwnd() != m_output.GetSafeHwnd()))
	{
		m_output.SendMessage(WM_VSCROLL, SB_BOTTOM);
	}
	else
	{
		m_output.SetSel(selection);
	}

	SendDlgItemMessage(IDC_REMOTE_CONSOLE_OUTPUT, EM_SCROLLCARET);
}

void c_remote_console_dialog::OnSize(UINT type, int width, int height)
{
	CDialog::OnSize(type, width, height);

	if (m_command.GetSafeHwnd())
	{
		HDWP positions = BeginDeferWindowPos(3);
		CRect command_rect;
		CRect label_rect;
		CRect output_rect;

		m_command.GetWindowRect(&command_rect);
		ScreenToClient(&command_rect);

		int command_height = command_rect.Height();
		int command_width = width - command_rect.left - k_remote_console_margin;
		int command_top = height - command_height - k_remote_console_margin;

		DeferWindowPos(positions, m_command.GetSafeHwnd(), NULL, command_rect.left, command_top, command_width, command_height, SWP_NOZORDER);

		m_command_label.GetWindowRect(&label_rect);
		ScreenToClient(&label_rect);
		DeferWindowPos(positions, m_command_label.GetSafeHwnd(), NULL, k_remote_console_margin, command_top + (command_height - label_rect.Height()) / 2 - 1, 0, 0, SWP_NOSIZE | SWP_NOZORDER);

		m_output.GetWindowRect(&output_rect);
		ScreenToClient(&output_rect);

		int output_width = width - output_rect.left - k_remote_console_margin;
		int output_height = command_top - output_rect.top - k_remote_console_margin;

		DeferWindowPos(positions, m_output.GetSafeHwnd(), NULL, 0, 0, output_width, output_height, SWP_NOMOVE | SWP_NOZORDER);

		EndDeferWindowPos(positions);
	}
}

void c_remote_console_dialog::OnSizing(UINT side, LPRECT rect)
{
	if (rect->right - rect->left < k_minimum_remote_console_size)
	{
		if (side == WMSZ_BOTTOMLEFT || side == WMSZ_LEFT || side == WMSZ_TOPLEFT)
		{
			rect->left = rect->right - k_minimum_remote_console_size;
		}
		else
		{
			rect->right = rect->left + k_minimum_remote_console_size;
		}
	}

	if (rect->bottom - rect->top < k_minimum_remote_console_size)
	{
		if (side == WMSZ_TOP || side == WMSZ_TOPLEFT || side == WMSZ_TOPRIGHT)
		{
			rect->top = rect->bottom - k_minimum_remote_console_size;
		}
		else
		{
			rect->bottom = rect->top + k_minimum_remote_console_size;
		}
	}

	CDialog::OnSizing(side, rect);
}

void c_remote_console_dialog::OnReceive(int error_code)
{
	char buffer[1024 + 1];
	unsigned long length = Receive(buffer, 1024);

	if (length != SOCKET_ERROR)
	{
		buffer[MIN(1024, length)] = 0;
		print(buffer);
	}
}

void c_remote_console_dialog::execute_command()
{
	CString command;

	m_command.GetWindowText(command);

	if (!command.IsEmpty() && connect() && remote_hs_expression_send(command))
	{
		int history_index = m_command.FindStringExact(0, command);

		if (history_index != CB_ERR)
		{
			m_command.DeleteString(history_index);
		}

		while (m_command.GetCount() > k_maximum_command_history)
		{
			m_command.DeleteString(m_command.GetCount() - 1);
		}

		m_command.InsertString(0, command);
		m_command.SetWindowText("");
	}
}

void c_remote_console_dialog::OnOK()
{
	if (GetFocus()->GetSafeHwnd() == m_command_info.hwndItem)
	{
		execute_command();
	}
}

void c_remote_console_dialog::save_preferences(structured_resource_node& node) const
{
	try
	{
		structured_resource_node& console_node = node["REMOTE_CON"];
		WINDOWPLACEMENT placement;

		GetWindowPlacement(&placement);

		if (!IsWindowVisible())
		{
			placement.showCmd = SW_HIDE;
		}

		console_node["WINDOWPLACEMENT"] << placement;

		for (int command_index = 0, command_count = m_command.GetCount(); command_index < command_count; command_index++)
		{
			CString command;

			m_command.GetLBText(command_index, command);
			*console_node.add_child("COMMAND_HISTORY") << command;
		}
	}
	catch (...)
	{
		error(_error_silent, "couldn't save preferences");
	}
}

void c_remote_console_dialog::load_preferences(structured_resource_node const& node)
{
	try
	{
		structured_resource_node const& console_node = node["REMOTE_CON"];
		structured_resource_node::const_iterator command_node = console_node.get_first_child("COMMAND_HISTORY");
		WINDOWPLACEMENT placement;

		try
		{
			console_node["WINDOWPLACEMENT"] >> placement;
			SetWindowPlacement(&placement);
		}
		catch (...)
		{
		}

		m_command.ResetContent();

		for (; command_node; ++command_node)
		{
			CString command;

			*command_node >> command;
			m_command.AddString(command);
		}
	}
	catch (...)
	{
	}
}
