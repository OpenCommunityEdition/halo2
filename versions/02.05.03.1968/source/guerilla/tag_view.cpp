/* ---------- headers */

#include "stdafx.h"
#include "guerilla/tag_view.h"

/* ---------- message map */

IMPLEMENT_DYNCREATE(tag_view, CFormView)

BEGIN_MESSAGE_MAP(tag_view, CFormView)
	ON_COMMAND(ID_VIEW_PAGE_DOWN, OnPageDown)
	ON_COMMAND(ID_VIEW_PAGE_UP, OnPageUp)
	ON_COMMAND(ID_VIEW_END, OnEndKey)
	ON_COMMAND(ID_VIEW_HOME, OnHomeKey)
	ON_COMMAND(ID_VIEW_NEXT_TAG, OnNextTag)
	ON_WM_PAINT()
END_MESSAGE_MAP()

/* ---------- code */

tag_view::tag_view() :
	CFormView(tag_view::IDD),
	m_size(0, 0),
	m_scroll_to_focus(FALSE)
{
}

tag_view::~tag_view()
{
}

void tag_view::resize_self_on_child_size_change(const CSize& old_size, const CSize& new_size)
{
	SetScrollSizes(MM_TEXT, CSize(m_totalLog.cx - old_size.cx + new_size.cx, m_totalLog.cy - old_size.cy + new_size.cy));
}

void tag_view::OnNextTag()
{
	static_cast<CMDIChildWnd*>(GetParentFrame())->GetMDIFrame()->MDINext();
}

void tag_view::OnPageDown()
{
	SCROLLINFO scroll_info;

	GetScrollInfo(SB_VERT, &scroll_info);

	CPoint position = GetScrollPosition();

	position.y += scroll_info.nPage;
	ScrollToPosition(position);
}

void tag_view::OnPageUp()
{
	SCROLLINFO scroll_info;

	GetScrollInfo(SB_VERT, &scroll_info);

	CPoint position = GetScrollPosition();

	position.y -= scroll_info.nPage;
	ScrollToPosition(position);
}

void tag_view::OnHomeKey()
{
	SCROLLINFO scroll_info;

	GetScrollInfo(SB_VERT, &scroll_info);

	CPoint position = GetScrollPosition();

	position.y = scroll_info.nMin;
	ScrollToPosition(position);
}

void tag_view::OnEndKey()
{
	SCROLLINFO scroll_info;

	GetScrollInfo(SB_VERT, &scroll_info);

	CPoint position = GetScrollPosition();

	position.y = scroll_info.nMax;
	ScrollToPosition(position);
}

void tag_view::OnPaint()
{
	CPaintDC dc(this);
	CRect rect(0, 0, 100, 100);
	CBrush brush;

	brush.Attach(GetStockObject(NULL_BRUSH));
	dc.FillRect(rect, &brush);
}
