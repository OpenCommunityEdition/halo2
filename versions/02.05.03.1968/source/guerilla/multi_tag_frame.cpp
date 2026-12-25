/* ---------- headers */

#include "stdafx.h"
#include "guerilla/multi_tag_frame.h"

/* ---------- message map */

IMPLEMENT_DYNCREATE(multi_tag_frame, base_guerilla_child_frame)

BEGIN_MESSAGE_MAP(multi_tag_frame, base_guerilla_child_frame)
	ON_WM_ERASEBKGND()
	ON_COMMAND(ID_EDIT_PASTE, OnEditPaste)
	ON_COMMAND(ID_EDIT_COPY, OnEditCopy)
	ON_WM_SETFOCUS()
END_MESSAGE_MAP()

/* ---------- code */

multi_tag_frame::multi_tag_frame() :
	active_grid(NULL)
{
}

multi_tag_frame::~multi_tag_frame()
{
}

void multi_tag_frame::save_modified_tags()
{
	tag_grid->try_save_modified_tags();
}

bool multi_tag_frame::try_to_close()
{
	return tag_grid->try_to_close();
}

BOOL multi_tag_frame::OnEraseBkgnd(CDC* dc)
{
	return TRUE;
}

void multi_tag_frame::OnEditPaste()
{
	active_grid->paste_from_clipboard();
}

void multi_tag_frame::OnEditCopy()
{
	active_grid->copy_to_clipboard();
}

BOOL multi_tag_frame::OnCreateClient(LPCREATESTRUCT create_struct, CCreateContext* context)
{
	base_guerilla_child_frame::OnCreateClient(create_struct, context);

	return TRUE;
}

void multi_tag_frame::save_preferences(structured_resource_node& node)
{
}

void multi_tag_frame::load_preferences(const structured_resource_node& node)
{
}

void multi_tag_frame::initialize_everything()
{
}

void multi_tag_frame::refresh()
{
	if (active_grid)
	{
		GetActiveDocument()->SetTitle(active_grid->get_title());
	}
}

bool multi_tag_frame::on_x_button_down(long button)
{
	return true;
}

void multi_tag_frame::open_tag(const char* name)
{
	tag_grid->open_tag(name);
	GetActiveDocument()->SetTitle(active_grid->get_title());
}

void multi_tag_frame::open_block(boost::shared_ptr<tag_block_path> path, bool new_window)
{
}
