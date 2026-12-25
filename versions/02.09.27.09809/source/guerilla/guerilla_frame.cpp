/* ---------- headers */

#include "stdafx.h"
#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "tag_files/tag_groups.h"
#include "guerilla/guerilla_frame.h"
#include "guerilla/base_guerilla_child_frame.h"
#include "guerilla/guerilla_application.h"
#include "guerilla/resource.h"
#include "guerilla/structured_resource.h"
#include "guerilla/structured_resource_windows.h"

/* ---------- constants */

#define THIS_FILE "guerilla_frame.cpp"

/* ---------- prototypes */

static structured_resource_node& operator<<(structured_resource_node& node, WINDOWPLACEMENT const& placement);
static structured_resource_node const& operator>>(structured_resource_node const& node, WINDOWPLACEMENT& placement);

/* ---------- message map */

IMPLEMENT_DYNAMIC(guerilla_frame, CMDIFrameWnd)

BEGIN_MESSAGE_MAP(guerilla_frame, CMDIFrameWnd)
	ON_WM_CLOSE()
	ON_COMMAND(ID_FILE_EXPORT_ALL, OnFileExportAll)
	ON_WM_CREATE()
	ON_COMMAND(ID_FOCUS_EXPLORER, OnFocusExplorer)
END_MESSAGE_MAP()

/* ---------- code */

guerilla_frame::guerilla_frame()
{
}

guerilla_frame::~guerilla_frame()
{
}

BOOL guerilla_frame::PreCreateWindow(CREATESTRUCT& create_structure)
{
	BOOL result = FALSE;

	if (CMDIFrameWnd::PreCreateWindow(create_structure))
	{
		create_structure.style &= ~FWS_ADDTOTITLE;
		result = TRUE;
	}

	return result;
}

void guerilla_frame::OnClose()
{
	guerilla.save_current_workspace();
	CMDIFrameWnd::OnClose();
}

static structured_resource_node& operator<<(structured_resource_node& node, WINDOWPLACEMENT const& placement)
{
	node["LENGTH"] << placement.length;
	node["FLAGS"] << placement.flags;
	node["SHOW_CMD"] << placement.showCmd;
	node["MIN_POSITION"] << placement.ptMinPosition;
	node["MAX_POSITION"] << placement.ptMaxPosition;
	node["NORMAL_POSITION"] << placement.rcNormalPosition;

	return node;
}

static structured_resource_node const& operator>>(structured_resource_node const& node, WINDOWPLACEMENT& placement)
{
	node["LENGTH"] >> placement.length;
	node["FLAGS"] >> placement.flags;
	node["SHOW_CMD"] >> placement.showCmd;
	node["MIN_POSITION"] >> placement.ptMinPosition;
	node["MAX_POSITION"] >> placement.ptMaxPosition;
	node["NORMAL_POSITION"] >> placement.rcNormalPosition;

	return node;
}

void guerilla_frame::save_preferences(structured_resource_node& node)
{
	try
	{
		structured_resource_node& main_frame = node["MAINFRAME"];

		m_explorer.save_preferences(main_frame["EXPLORER_BAR"]);

		WINDOWPLACEMENT placement;

		GetWindowPlacement(&placement);
		main_frame["WINDOWPLACEMENT"] << placement;

		CMDIChildWnd* first_child = MDIGetActive();
		CMDIChildWnd* child = NULL;

		MDINext();
		while (child != first_child)
		{
			child = MDIGetActive();
			if (child->IsKindOf(RUNTIME_CLASS(base_guerilla_child_frame)))
			{
				structured_resource_node::iterator tag_frame = main_frame.add_child("TAG_FRAME");
				WINDOWPLACEMENT child_placement;

				child->GetWindowPlacement(&child_placement);
				(*tag_frame)["WINDOWPLACEMENT"] << child_placement;

				CDocTemplate* document_template = child->GetActiveDocument()->GetDocTemplate();
				CString document_type;

				document_template->GetDocString(document_type, CDocTemplate::regFileTypeId);
				(*tag_frame)["DOC_TYPE_ID"] << document_type;
				(*tag_frame)["PATH"] << child->GetActiveDocument()->GetPathName();
				static_cast<base_guerilla_child_frame*>(child)->save_preferences((*tag_frame)["FRAME_DATA"]);
			}
			MDINext();
		}
	}
	catch (std::exception const&)
	{
		error(_error_silent, "couldn't save preferences");
	}
}

void guerilla_frame::load_preferences(structured_resource_node const& node)
{
	try
	{
		structured_resource_node const& main_frame = node["MAINFRAME"];

		try
		{
			m_explorer.load_preferences(main_frame["EXPLORER_BAR"]);
		}
		catch (std::exception const&)
		{
		}

		try
		{
			WINDOWPLACEMENT placement;

			main_frame["WINDOWPLACEMENT"] >> placement;
			SetWindowPlacement(&placement);
		}
		catch (std::exception const&)
		{
		}

		CRect window_rectangle;

		GetWindowRect(window_rectangle);
		guerilla_application& application = guerilla;

		for (structured_resource_node::const_iterator tag_frame = main_frame.get_first_child("TAG_FRAME"); tag_frame; ++tag_frame)
		{
			try
			{
				CString path;
				CString document_type;
				WINDOWPLACEMENT placement;

				(*tag_frame)["WINDOWPLACEMENT"] >> placement;
				(*tag_frame)["DOC_TYPE_ID"] >> document_type;
				(*tag_frame)["PATH"] >> path;

				CDocTemplate* document_template = application.FindDocTemplate(document_type);

				if (document_template)
				{
					CDocument* document = document_template->OpenDocumentFile(path);

					if (document)
					{
						POSITION position = document->GetFirstViewPosition();
						CFrameWnd* frame = document->GetNextView(position)->GetParentFrame();

						match_assert(THIS_FILE, 225, frame);
						match_assert(THIS_FILE, 226, frame->IsKindOf(RUNTIME_CLASS(base_guerilla_child_frame)));
						static_cast<base_guerilla_child_frame*>(frame)->load_preferences((*tag_frame)["FRAME_DATA"]);

						CRect frame_rectangle(placement.rcNormalPosition);

						frame->GetParent()->ClientToScreen(frame_rectangle);
						if (frame_rectangle.left <= window_rectangle.right &&
							frame_rectangle.top <= window_rectangle.bottom &&
							frame_rectangle.right >= window_rectangle.left &&
							frame_rectangle.bottom >= window_rectangle.top)
						{
							frame->SetWindowPlacement(&placement);
						}
					}
				}
			}
			catch (std::exception const&)
			{
			}
		}
	}
	catch (std::exception const&)
	{
	}
}

int guerilla_frame::OnCreate(LPCREATESTRUCT create_structure)
{
	if (CMDIFrameWnd::OnCreate(create_structure) == -1)
	{
		return -1;
	}

	EnableDocking(CBRS_ALIGN_ANY);
	if (m_explorer_dialog_bar.Create(this, &m_explorer, "Hello!", explorer_tree_bar::IDD, WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | CBRS_LEFT))
	{
		m_explorer_dialog_bar.SetBarStyle(m_explorer_dialog_bar.GetBarStyle() | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC);
		m_explorer_dialog_bar.EnableDocking(CBRS_ALIGN_ANY);
		DockControlBar(&m_explorer_dialog_bar);
	}

	return 0;
}

BOOL guerilla_frame::Create(LPCTSTR class_name, LPCTSTR window_name, DWORD style, RECT const& rectangle, CWnd* parent, UINT id, CCreateContext* context)
{
	return CWnd::Create(class_name, window_name, style, rectangle, parent, id, context);
}

BOOL guerilla_frame::update_idle()
{
	return m_explorer.update_idle();
}

void guerilla_frame::OnFocusExplorer()
{
	m_explorer.SetFocus();
}

void guerilla_frame::OnFileExportAll()
{
	static_cast<guerilla_application*>(AfxGetApp())->OnFileExportAll();
}

void guerilla_frame::refresh_file_status(char const* path)
{
	m_explorer.refresh_file_status(path);
}
