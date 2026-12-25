/* ---------- headers */

#include "stdafx.h"
#include "sapien/hierarchy_view.h"
#include "sapien/block_filter_container_node.h"
#include "sapien/dynamic_context_menu.h"
#include "sapien/editor.h"
#include "sapien/editor_facade_interface.h"
#include "sapien/editor_view_undo.h"
#include "sapien/hierarchy_item_container.h"
#include "sapien/field_information_extractor.h"
#include "sapien/item_transactions.h"
#include "sapien/new_hierarchy_items.h"
#include "sapien/node_information_facade.h"
#include "sapien/scenario_type_list_dlg.h"

#include <algorithm>
#include <vector>

/* ---------- constants */

#define THIS_FILE ".\\hierarchy_view.cpp"

enum
{
	k_maximum_node_path_length = 256,
};

/* The numbers of the resources. */
enum
{
	_node_open_icon = 201,
	_node_icon = 202,
	_node_closed_icon = 203,
	_item_selected_icon = 248,
	_item_icon = 251,

	/* the hand of Windows, which the headers only have for Windows 2000 */
	_hand_cursor = 32649,

	_hierarchy_add_button = 1012,
	_hierarchy_edit_button = 1013,
	_hierarchy_delete_button = 1014,
};

/* ---------- structures */

/* The path to the selected node of the tree. */
class hierarchy_view_undo_state : public editor_view_undo_state
{
public:
	virtual void read_from_file(structured_resource_node const &node)
	{
	}

	virtual void write_to_file(structured_resource_node *node) const
	{
	}

	std::vector<dword> node_path;
	int list_view_top_index;
};

/* The menu of the right mouse button. The handlers of the messages of the view provide its lines. */
class c_hierarchy_context_menu : public c_dynamic_context_menu
{
public:
	c_hierarchy_context_menu(HWND parent, POINT point, hierarchy_menu_items *menu_items) :
		c_dynamic_context_menu(parent, point),
		m_menu_items(menu_items),
		m_selected_index(NONE)
	{
		hierarchy_view_message_handler *previous_handler = NULL;
		long item_index = 0;

		for (hierarchy_menu_items::iterator iter = menu_items->begin(), end = menu_items->end(); iter != end; ++iter)
		{
			if (iter->handler != previous_handler && previous_handler)
			{
				add_separator(get_menu());
			}

			previous_handler = iter->handler;

			if (iter->handler)
			{
				add_item(get_menu(), item_index, iter->text);
			}

			item_index++;
		}
	}

	s_hierarchy_menu_item *get_selected_item()
	{
		return m_selected_index != NONE ? &(*m_menu_items)[m_selected_index] : NULL;
	}

protected:
	virtual void on_open_submenu(CMenuHandle menu, long value, long index)
	{
	}

	virtual long on_select_item(long value)
	{
		if (PIN(value, 0, (long)m_menu_items->size() - 1) == value)
		{
			m_selected_index = value;
		}
		else
		{
			m_selected_index = NONE;
		}

		return m_selected_index;
	}

private:
	hierarchy_menu_items *m_menu_items;
	long m_selected_index;
};

/* ---------- prototypes */

/* The container in the tree that shows the block with the definition, or NULL. */
hierarchy_item_container *find_block_hierarchy_container(tag_block_definition const *definition);

/* Tells the item about the folder, if it is one that shows the folders of a block. */
static void hierarchy_item_navigate_to_folder(hierarchy_item_base *item, long folder_index);

/* ---------- globals */

static CScenarioTypeListDlg scenario_type_list;
type_list_interface *global_type_list = &scenario_type_list;
c_hierarchy_view_interface *global_hierarchy_view;

/* ---------- code */

static void hierarchy_item_navigate_to_folder(hierarchy_item_base *item, long folder_index)
{
	c_block_filter_container_node *filter_node = dynamic_cast<c_block_filter_container_node *>(item);

	if (filter_node)
	{
		filter_node->navigate_to_folder(folder_index);
	}
}

CInstanceListView::CInstanceListView() :
	m_dragging(false),
	m_drag_cursor(NULL),
	m_saved_cursor(NULL)
{
}

LRESULT CInstanceListView::OnTimer(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	if (wParam == m_scroll_timer && m_dragging)
	{
		CPoint point(GetMessagePos());
		CRect client_rect;
		LVHITTESTINFO hit_test;
		int scroll_distance = 0;

		GetClientRect(&client_rect);
		hit_test.pt = point;
		ScreenToClient(&hit_test.pt);
		HitTest(&hit_test);

		if (hit_test.flags & LVHT_ABOVE)
		{
			scroll_distance = -MAX(-hit_test.pt.y, k_minimum_drag_scroll_distance);
		}

		if (hit_test.flags & LVHT_BELOW)
		{
			scroll_distance += MAX(client_rect.top - client_rect.bottom + hit_test.pt.y, k_minimum_drag_scroll_distance);
		}

		Scroll(CSize(0, scroll_distance));
		bHandled = TRUE;
	}
	else
	{
		bHandled = FALSE;
	}

	return TRUE;
}

LRESULT CInstanceListView::OnMouseMove(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	bHandled = FALSE;

	if (m_dragging)
	{
		CPoint client_point(lParam);
		CPoint point = client_point;
		long drop_index;

		ClientToScreen(&point);
		CImageList::DragShowNolock(FALSE);

		if (::WindowFromPoint(point) != m_hWnd)
		{
			LVHITTESTINFO hit_test;

			hit_test.pt = client_point;
			HitTest(&hit_test);

			if ((hit_test.flags & (LVHT_ABOVE | LVHT_BELOW)) && !m_scroll_timer)
			{
				m_scroll_timer = SetTimer(1, k_drag_scroll_timer_period);
			}

			drop_index = k_no_drop_index;
		}
		else
		{
			if (m_scroll_timer)
			{
				KillTimer(m_scroll_timer);
				m_scroll_timer = 0;
			}

			CRect item_rect;
			int top_index;
			int line;

			m_drag_cursor = m_saved_cursor;
			top_index = GetTopIndex();
			GetItemRect(top_index, &item_rect, LVIR_BOUNDS);
			line = client_point.y - item_rect.Height() / 2 - item_rect.top;
			line = line < 0 ? NONE : line / item_rect.Height();
			drop_index = top_index + PIN(line, NONE, GetItemCount() - 1);
		}

		if (m_drop_index != drop_index)
		{
			RedrawItems(m_drop_index, m_drop_index + 1);
			RedrawItems(drop_index, drop_index + 1);
			m_drop_index = drop_index;
			UpdateWindow();
		}

		CImageList::DragShowNolock(TRUE);
		CImageList::DragMove(point);
	}

	return 0;
}

void CInstanceListView::end_drag(bool drop)
{
	CImageList::DragLeave(GetDesktopWindow());
	CImageList::EndDrag();
	m_drag_image.Destroy();
	SetCursor(m_saved_cursor);
	m_dragging = false;
	RedrawItems(m_drop_index, m_drop_index + 1);
	UpdateWindow();
	ReleaseCapture();

	if (m_scroll_timer)
	{
		KillTimer(m_scroll_timer);
		m_scroll_timer = 0;
	}

	if (drop && m_drop_index >= NONE)
	{
		global_hierarchy_facade_interface->move_selected_items(m_drop_index);
	}

	m_drop_index = k_no_drop_index;
}

void CInstanceListView::allow_drag(bool allow)
{
	if (m_dragging)
	{
		end_drag(false);
	}

	m_drag_allowed = allow;
}

void CInstanceListView::begin_drag(POINT point)
{
	if (m_drag_allowed)
	{
		POINT image_point;
		int focus_index;
		int selected_index;

		m_drop_index = k_no_drop_index;
		m_scroll_timer = 0;
		focus_index = GetNextItem(NONE, LVNI_FOCUSED);
		selected_index = GetNextItem(focus_index, LVNI_SELECTED);
		m_drag_image = CreateDragImage(focus_index, &image_point);

		if (selected_index != NONE)
		{
			POINT second_image_point;
			CImageList second_image = CreateDragImage(selected_index, &second_image_point);
			CImageList first_image = m_drag_image.Detach();

			m_drag_image = ImageList_Merge(first_image, 0, second_image, 0, second_image_point.x - image_point.x, second_image_point.y - image_point.y);
			first_image.Destroy();
			second_image.Destroy();
		}

		m_dragging = true;
		SetCapture();
		m_drag_cursor = LoadCursor(NULL, MAKEINTRESOURCE(_hand_cursor));
		m_saved_cursor = GetCursor();
		m_drag_image.BeginDrag(0, point.x - image_point.x, point.y - image_point.y);
		CImageList::DragEnter(::GetDesktopWindow(), point);
	}
}

new_hierarchy_item &CTreelistviewView::get_node_handler(HTREEITEM tree_item)
{
	static hierarchy_item_base null_node;
	new_hierarchy_item *node = &null_node;

	if (tree_item)
	{
		node = (new_hierarchy_item *)CTreeItem(tree_item, &m_tree_view).GetData();
	}

	return *node;
}

new_hierarchy_item &CTreelistviewView::selected_node_handler()
{
	return get_node_handler(m_tree_view.GetSelectedItem());
}

void CTreelistviewView::initialize_me_first()
{
	CRect client_rect;

	GetClientRect(&client_rect);
	SetSplitterPos(client_rect.Width() / 2);
	mission = create_hierarchy(m_tree_view);
}

void CTreelistviewView::initialize_for_new_map()
{
	reset(NULL);
}

void CTreelistviewView::dispose_from_old_map()
{
	if (m_active_tree_item)
	{
		m_active_tree_item->on_node_lose_focus(*this);
		m_active_tree_item = NULL;
	}

	m_message_blackboard.clear_descriptor();

	HWND window = UnsubclassWindow();

	mission->dispose_data(*this);
	SubclassWindow(window);
}

void CTreelistviewView::update(bit_vector const &selected_items)
{
	selected_node_handler().on_update(*this, selected_items);
}

void CTreelistviewView::enter_tree_item(HTREEITEM tree_item)
{
	if (tree_item)
	{
		new_hierarchy_item &selected_node = get_node_handler(tree_item);
		node_information_facade *node_info = static_cast<hierarchy_item_container &>(selected_node).node_info.get();
		s_hierarchy_view_message_descriptor descriptor;

		m_active_tree_item = &selected_node;
		descriptor.extractor = node_info->get_field_extractor();
		m_message_blackboard.set_descriptor(descriptor);
		started_operations.set(_active_type_changed);
		global_hierarchy_facade_interface->set_active_node_information(node_info);
		started_operations.reset(_active_type_changed);
		selected_node.on_node_set_focus(*this);
	}
}

void CTreelistviewView::leave_tree_item(HTREEITEM tree_item)
{
	global_hierarchy_facade_interface->on_leave_active_node();

	if (tree_item)
	{
		new_hierarchy_item &selected_node = get_node_handler(tree_item);

		match_warn(THIS_FILE, 604, m_active_tree_item==&selected_node);

		selected_node.on_node_lose_focus(*this);
	}

	m_active_tree_item = NULL;
}

void CTreelistviewView::reset(editor_view_undo_collection const *undo_collection)
{
	HWND window = UnsubclassWindow();

	mission->reset_data();
	m_tree_view.Invalidate(FALSE);
	SubclassWindow(window);

	bool selection_restored = false;
	HTREEITEM selected_item = m_tree_view.GetSelectedItem();
	int top_index = m_list_view.GetTopIndex();

	m_tree_view.SetRedraw(FALSE);

	if (undo_collection)
	{
		boost::shared_ptr<editor_view_undo_state const> undo_state = undo_collection->get_undo_info(typeid(*this));
		hierarchy_view_undo_state const *view_state = dynamic_cast<hierarchy_view_undo_state const *>(undo_state.get());

		if (view_state)
		{
			top_index = view_state->list_view_top_index;

			new_hierarchy_item *node = mission->find_node(&view_state->node_path.front(), view_state->node_path.size());

			if (node)
			{
				selection_restored = static_cast<hierarchy_item_container *>(node)->tree_item.Select() != FALSE;
			}
		}
	}

	if (!selection_restored)
	{
		if (m_active_tree_item)
		{
			m_active_tree_item->on_node_lose_focus(*this);
			m_active_tree_item = NULL;
		}

		enter_tree_item(selected_item);
	}

	m_list_view.EnsureVisible(top_index, FALSE);
	m_list_view.EnsureVisible(top_index + MAX(m_list_view.GetCountPerPage(), 1) - 1, FALSE);
	m_tree_view.SetRedraw(TRUE);
	m_tree_view.Invalidate(FALSE);
}

void CTreelistviewView::add_undo_state(editor_view_undo_collection *undo_collection, bool redo)
{
	boost::shared_ptr<hierarchy_view_undo_state> undo_state(new hierarchy_view_undo_state);

	if (!redo)
	{
		if (m_active_tree_item)
		{
			new_hierarchy_item &selected_node = *m_active_tree_item;
			dword tag_array[k_maximum_node_path_length];
			dword *end = selected_node.save_node_path(tag_array, NUMBEROF(tag_array));

			match_warn(THIS_FILE, 527, mission->find_node(tag_array, end-tag_array)==&selected_node);

			undo_state->node_path.clear();
			undo_state->node_path.insert(undo_state->node_path.begin(), tag_array, end);
			undo_state->list_view_top_index = m_list_view.GetTopIndex();
		}
	}

	undo_collection->add_undo_info(typeid(*this), undo_state);
}

void CTreelistviewView::on_new_item(new_item_transaction const &transaction)
{
	selected_node_handler().on_new_item(*this, transaction);
}

void CTreelistviewView::on_delete_selected_items(delete_item_transaction const &transaction)
{
	selected_node_handler().on_delete_item(*this, transaction);
}

void CTreelistviewView::on_set_selection(select_item_transaction const &transaction)
{
	selected_node_handler().on_select_item(*this, transaction);
}

void CTreelistviewView::on_invalidate_items(invalidate_item_transaction const &transaction)
{
	selected_node_handler().on_invalidate_items(*this, transaction);
}

void CTreelistviewView::on_active_type_changed()
{
}

void CTreelistviewView::on_activate_selection(select_item_transaction const &transaction)
{
}

void CTreelistviewView::navigate_to_block(tag_block_definition const *definition, long element_index)
{
	hierarchy_item_container *container = find_block_hierarchy_container(definition);

	if (container && container->tree_item.Select())
	{
		global_game_view_facade->set_selection(element_index, true);
	}
}

void CTreelistviewView::navigate_to_folder(long folder_index)
{
	new_hierarchy_item &selected_node = selected_node_handler();

	selected_node.reset_data();

	hierarchy_item_container *container = dynamic_cast<hierarchy_item_container *>(&selected_node);

	if (container)
	{
		container->for_each_item(hierarchy_item_navigate_to_folder, folder_index);
	}
}

LRESULT CTreelistviewView::OnTVSelChanged(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	NMTREEVIEW *notification = (NMTREEVIEW *)pnmh;

	if (notification->itemNew.hItem != notification->itemOld.hItem)
	{
		leave_tree_item(notification->itemOld.hItem);
		enter_tree_item(notification->itemNew.hItem);
	}

	RefreshButtons();

	return 0;
}

void CTreelistviewView::show_context_menu(long from_list_view, HWND window, POINT point)
{
	hierarchy_menu_items menu_items;
	s_hierarchy_view_message message;

	message.type = _hierarchy_view_message_build_menu;
	message.from_list_view = from_list_view;
	message.node_tag = global_editor_facade->get_current_node_tag();
	message.extractor = global_editor_facade->get_field_extractor();
	message.point = point;
	message.focus_index = global_editor_facade->get_current_focus_index();
	message.selected_items = global_editor_facade->get_current_selection();
	message.window = window;
	message.menu_items = &menu_items;
	message.selected_menu_item = NULL;
	m_message_blackboard.post_message(message);

	if (!menu_items.empty())
	{
		std::stable_sort(menu_items.begin(), menu_items.end());

		c_hierarchy_context_menu menu(window, point, &menu_items);

		menu.run();

		s_hierarchy_menu_item *selected_item = menu.get_selected_item();

		if (selected_item && selected_item->handler)
		{
			message.type = _hierarchy_view_message_menu_item_selected;
			message.menu_items = NULL;
			message.selected_menu_item = selected_item;
			selected_item->handler->process_post(message);
		}
	}
}

LRESULT CTreelistviewView::OnTVRightClick(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	CPoint point(GetMessagePos());
	TVHITTESTINFO hit_test;

	m_tree_view.ScreenToClient(&point);
	hit_test.pt = point;

	HTREEITEM tree_item = m_tree_view.HitTest(&hit_test);

	if (tree_item)
	{
		m_tree_view.SelectItem(tree_item);
		show_context_menu(false, m_tree_view, point);
	}

	return TRUE;
}

LRESULT CTreelistviewView::OnLVRightClick(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	show_context_menu(true, m_list_view, ((NMITEMACTIVATE *)pnmh)->ptAction);

	return 0;
}

LRESULT CTreelistviewView::OnTVGetDispInfo(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	NMTVDISPINFO *display_info = (NMTVDISPINFO *)pnmh;
	CTreeItem tree_item(display_info->item.hItem, &m_tree_view);

	get_node_handler(tree_item).on_node_get_disp_info(display_info->item, tree_item);

	return 0;
}

void validate_list_selection_state(CListViewCtrl &ctrl, bit_vector const &selection_state)
{
	int next_list_view_item = NONE;
	long next_transaction_item = NONE;

	do
	{
		next_list_view_item = ctrl.GetNextItem(next_list_view_item, LVNI_SELECTED);
		next_transaction_item = selection_state.next_set_flag(next_transaction_item);
	} while (next_list_view_item != NONE);
}

LRESULT CTreelistviewView::OnRefreshManually(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	selected_node_handler().on_refresh_manually(*this);

	return 0;
}

void CTreelistviewView::request_refresh()
{
	PostMessage(WM_REFRESH_MANUALLY);
}

LRESULT CTreelistviewView::OnLVNotify(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	LRESULT result = 0;

	bHandled = FALSE;

	if (PIN((int)pnmh->code, (int)LVN_LAST, (int)LVN_FIRST) == (int)pnmh->code)
	{
		if (&selected_node_handler() == m_active_tree_item)
		{
			selected_node_handler().on_list_view_notify(*this, pnmh, result, bHandled);
		}
	}

	return result;
}

LRESULT CTreelistviewView::OnLVBeginDrag(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	m_list_view.begin_drag(((NMLISTVIEW *)pnmh)->ptAction);

	return 0;
}

/* While items are dragged, a line shows where they go. */
LRESULT CTreelistviewView::OnLVCustomDraw(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	NMLVCUSTOMDRAW *custom_draw = (NMLVCUSTOMDRAW *)pnmh;
	LRESULT result = CDRF_DODEFAULT;

	bHandled = m_list_view.m_dragging;

	if (m_list_view.m_dragging)
	{
		switch (custom_draw->nmcd.dwDrawStage)
		{
		case CDDS_PREPAINT:
			result = CDRF_NOTIFYITEMDRAW;
			break;
		case CDDS_ITEMPREPAINT:
			result = CDRF_NOTIFYPOSTPAINT;
			break;
		case CDDS_ITEMPOSTPAINT:
		{
			CDCHandle dc(custom_draw->nmcd.hdc);
			long item_index = custom_draw->nmcd.dwItemSpec;
			CRect item_rect;

			m_list_view.GetItemRect(item_index, &item_rect, LVIR_BOUNDS);

			if (item_index == m_list_view.m_drop_index)
			{
				item_rect.top = item_rect.bottom - ((m_list_view.m_drop_index == m_list_view.GetItemCount() - 1) + 1);
				dc.Rectangle(&item_rect);
			}
			else if (item_index == m_list_view.m_drop_index + 1)
			{
				item_rect.bottom = item_rect.top + (m_list_view.m_drop_index == NONE) + 1;
				dc.Rectangle(&item_rect);
			}
			break;
		}
		}
	}

	return result;
}

LRESULT CTreelistviewView::OnLVGetDispInfo(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	NMLVDISPINFO *display_info = (NMLVDISPINFO *)pnmh;

	display_info->item.lParam = m_list_view.GetItemData(display_info->item.iItem);
	selected_node_handler().on_item_get_disp_info(*this, display_info->item);

	return 0;
}

LRESULT CTreelistviewView::OnItemActivate(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	global_editor_facade->activate_selection();

	return 0;
}

LRESULT CTreelistviewView::OnLVKeyDown(int idCtrl, NMHDR *pnmh, BOOL &bHandled)
{
	NMLVKEYDOWN *key_down = (NMLVKEYDOWN *)pnmh;

	if (key_down->wVKey != VK_DELETE)
	{
		bHandled = FALSE;
	}
	else if (editor_get_command_active_state(1))
	{
		global_editor_facade->delete_selected_items();
	}

	return bHandled;
}

LRESULT CTreelistviewView::OnCreate(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	global_hierarchy_view = this;
	mission = NULL;
	m_label_edit_enabled = false;
	unknown_1DC = 0;
	started_operations.reset();
	selection_queued = false;
	items_deleted = false;
	queued_item_count = 0;
	m_active_tree_item = NULL;

	SetSplitterExtendedStyle(0);
	CSplitterWindow::OnCreate(uMsg, wParam, lParam, bHandled);

	m_tree_view.Create(m_hWnd, rcDefault, NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | TVS_HASBUTTONS | TVS_HASLINES | TVS_LINESATROOT | TVS_EDITLABELS | TVS_SHOWSELALWAYS, WS_EX_CLIENTEDGE);
	m_tree_view.SetDlgCtrlID(_hierarchy_tree_view_id);

	m_list_view.Create(m_hWnd, rcDefault, NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | LVS_REPORT | LVS_SHOWSELALWAYS, WS_EX_CLIENTEDGE, _hierarchy_list_view_id);
	m_list_view.SetExtendedListViewStyle(LVS_EX_FULLROWSELECT, LVS_EX_FULLROWSELECT);
	m_list_view.InsertColumn(0, "Element", LVCFMT_LEFT, 150, NONE);

	CImageList image_list;

	image_list.Create(16, 16, ILC_MASK, 3, 6);
	image_list.AddIcon(LoadIcon(_Module.GetResourceInstance(), MAKEINTRESOURCE(_node_closed_icon)));
	image_list.AddIcon(LoadIcon(_Module.GetResourceInstance(), MAKEINTRESOURCE(_node_open_icon)));
	image_list.AddIcon(LoadIcon(_Module.GetResourceInstance(), MAKEINTRESOURCE(_node_icon)));
	m_tree_view.SetImageList(image_list, TVSIL_NORMAL);

	image_list.Create(16, 16, ILC_MASK, 1, 6);
	image_list.AddIcon(LoadIcon(_Module.GetResourceInstance(), MAKEINTRESOURCE(_item_icon)));
	image_list.AddIcon(LoadIcon(_Module.GetResourceInstance(), MAKEINTRESOURCE(_item_selected_icon)));
	m_list_view.SetImageList(image_list, LVSIL_SMALL);

	SetSplitterPanes(m_tree_view, m_list_view);

	return 0;
}

LRESULT CTreelistviewView::OnDestroy(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL &bHandled)
{
	HWND window = UnsubclassWindow();

	destroy_hierarchy(mission);
	mission = NULL;
	SubclassWindow(window);
	m_tree_view.DeleteAllItems();
	m_list_view.DeleteAllItems();

	return 0;
}

LRESULT CTreelistviewView::OnAddItem(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL &bHandled)
{
	if (editor_get_command_active_state(0))
	{
		long item_index = global_editor_facade->add_item(true);

		if (item_index != NONE)
		{
			global_game_view_facade->set_selection(item_index, false);
		}
	}

	return 0;
}

LRESULT CTreelistviewView::OnDelete(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL &bHandled)
{
	if (editor_get_command_active_state(1))
	{
		global_editor_facade->delete_selected_items();
	}

	return 0;
}

LRESULT CTreelistviewView::OnEditTypes(WORD wNotifyCode, WORD wID, HWND hWndCtl, BOOL &bHandled)
{
	if (!scenario_type_list.m_hWnd)
	{
		scenario_type_list.Create(*this);
		scenario_type_list.ShowWindow(SW_SHOW);
	}

	return 0;
}

void CTreelistviewView::RefreshButtons()
{
	::EnableWindow(m_dialog_bar.GetDlgItem(_hierarchy_add_button), editor_get_command_active_state(0));
	::EnableWindow(m_dialog_bar.GetDlgItem(_hierarchy_delete_button), editor_get_command_active_state(1));
	::EnableWindow(m_dialog_bar.GetDlgItem(_hierarchy_edit_button), editor_get_command_active_state(2));
}
