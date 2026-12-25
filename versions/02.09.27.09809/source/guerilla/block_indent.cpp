/* ---------- headers */

#include "stdafx.h"
#include "guerilla/block_indent.h"

/* ---------- prototypes */

LRESULT CALLBACK block_indent_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);

/* ---------- message map */

IMPLEMENT_DYNCREATE(block_indent, CStatic)

BEGIN_MESSAGE_MAP(block_indent, CWnd)
	ON_WM_ERASEBKGND()
	ON_WM_PAINT()
	ON_WM_ENABLE()
END_MESSAGE_MAP()

/* ---------- globals */

BOOL block_indent::m_bRegistered = block_indent::Register();

/* ---------- code */

BOOL block_indent::Register()
{
	WNDCLASS window_class;

	window_class.style = CS_GLOBALCLASS | CS_VREDRAW | CS_HREDRAW;
	window_class.lpfnWndProc = block_indent_proc;
	window_class.cbClsExtra = 0;
	window_class.cbWndExtra = 0;
	window_class.hInstance = NULL;
	window_class.hIcon = NULL;
	window_class.hCursor = LoadCursor(NULL, IDC_ARROW);
	window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	window_class.lpszMenuName = NULL;
	window_class.lpszClassName = "block_indent";
	return RegisterClass(&window_class) != 0;
}

LRESULT CALLBACK block_indent_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
	switch (message)
	{
	case WM_NCCREATE:
		return (new block_indent)->SubclassWindow(window);
	default:
		return DefWindowProc(window, message, wparam, lparam);
	}
}

block_indent::block_indent()
{
	m_draw_top_line = TRUE;
	m_fill_color = GetSysColor(COLOR_BTNSHADOW);
	m_top_left_color = GetSysColor(COLOR_3DDKSHADOW);
	m_bottom_right_color = GetSysColor(COLOR_3DLIGHT);
}

block_indent::~block_indent()
{
}

WNDPROC* block_indent::GetSuperWndProcAddr()
{
	static WNDPROC super_window_proc;

	return &super_window_proc;
}

void block_indent::set_colors(COLORREF fill_color, COLORREF top_left_color, COLORREF bottom_right_color)
{
	m_fill_color = fill_color;
	m_top_left_color = top_left_color;
	m_bottom_right_color = bottom_right_color;
}

void block_indent::set_draw_top_line(BOOL draw_top_line)
{
	m_draw_top_line = draw_top_line;
}

BOOL block_indent::OnEraseBkgnd(CDC* dc)
{
	return TRUE;
}

void block_indent::OnPaint()
{
	CPaintDC dc(this);
	RECT client_rect;
	RECT fill_rect;

	GetClientRect(&client_rect);
	fill_rect = client_rect;
	if (m_draw_top_line)
	{
		fill_rect.top++;
	}
	fill_rect.bottom--;
	fill_rect.left++;
	fill_rect.right--;

	CBrush brush;

	brush.CreateSolidBrush(m_fill_color);
	dc.Draw3dRect(&client_rect, m_top_left_color, m_bottom_right_color);
	dc.FillRect(&fill_rect, &brush);
}

void block_indent::OnEnable(BOOL enable)
{
	Invalidate();
}
