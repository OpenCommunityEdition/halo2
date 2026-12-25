#ifndef __BIQUAD_GRAPH_DIALOG_H__
#define __BIQUAD_GRAPH_DIALOG_H__
#pragma once

/* ---------- headers */

#include <memory>
#include "guerilla/field_dialog.h"
#include "guerilla/resource.h"
#include "guerilla/function_dc.h"

/* ---------- types */

/* Draws the frequency response of a biquad filter. */
class c_biquad_graph_dialog : public field_dialog
{
	DECLARE_DYNCREATE(c_biquad_graph_dialog)

public:
	c_biquad_graph_dialog();
	virtual ~c_biquad_graph_dialog();

	enum
	{
		IDD = IDD_BIQUAD_GRAPH
	};

	virtual int create(CWnd* parent, field_information* field_info);

protected:
	virtual void DoDataExchange(CDataExchange* data_exchange);

	afx_msg void OnHScroll(UINT code, UINT position, CScrollBar* scroll_bar);
	afx_msg void OnPaint();
	afx_msg void OnSelchangeFilterType();

	DECLARE_MESSAGE_MAP()

private:
	void draw_graph(CDC* dc);
	void update_graph();

	CSliderCtrl m_frequency_slider;
	CSliderCtrl m_q_slider;
	CComboBox m_filter_type;
	std::auto_ptr<c_function_dc> m_graph_dc;
	CRect m_graph_rect;
};

#endif // __BIQUAD_GRAPH_DIALOG_H__
