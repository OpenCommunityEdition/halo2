#ifndef __MULTI_TAG_FRAME_H__
#define __MULTI_TAG_FRAME_H__
#pragma once

/* ---------- headers */

#include "guerilla/base_guerilla_child_frame.h"
#include "guerilla/tag_edit_grid.h"

#include <boost/shared_ptr.hpp>
#include <stack>

/* ---------- types */

class multi_tag_frame : public base_guerilla_child_frame, public tag_grid_frame_facade
{
	DECLARE_DYNCREATE(multi_tag_frame)

public:
	multi_tag_frame();
	virtual ~multi_tag_frame();

	void open_tag(const char* name);
	void save_modified_tags();
	bool try_to_close();

	virtual void save_preferences(structured_resource_node& node);
	virtual void load_preferences(const structured_resource_node& node);

	virtual void initialize_everything();
	virtual void open_block(boost::shared_ptr<tag_block_path> path, bool new_window);
	virtual void refresh();
	virtual bool on_x_button_down(long button);

	virtual BOOL OnCreateClient(LPCREATESTRUCT create_struct, CCreateContext* context);

protected:
	afx_msg BOOL OnEraseBkgnd(CDC* dc);
	afx_msg void OnEditPaste();
	afx_msg void OnEditCopy();
	DECLARE_MESSAGE_MAP()

private:
	boost::shared_ptr<tag_edit_grid> tag_grid;
	edit_grid* active_grid;
	std::stack<boost::shared_ptr<edit_grid> > block_grids;
};

#endif // __MULTI_TAG_FRAME_H__
