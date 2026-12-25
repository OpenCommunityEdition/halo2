/* ---------- headers */

#include "stdafx.h"
#include "sapien/block_list_view_node.h"

#include "guerilla/tag_information.h"
#include "sapien/editor_facade_interface.h"
#include "sapien/hierarchy_view.h"
#include "sapien/item_transactions.h"

#include <algorithm>
#include <functional>

/* ---------- constants */

#define THIS_FILE ".\\block_list_view_node.cpp"

enum
{
	k_default_column_width = 75,
	k_maximum_column_name_length = 64,
	k_maximum_field_value_name_length = 256
};

/* ---------- types */

/* Sets a flag for as long as it exists: c_reentrancy_guard without its assertion. */
class c_updating_lock
{
public:
	c_updating_lock(bool &flag) :
		m_flag(flag),
		m_already_set(flag)
	{
		if (!m_already_set)
		{
			m_flag = true;
		}
	}

	~c_updating_lock()
	{
		if (!m_already_set)
		{
			m_flag = false;
		}
	}

	bool already_set() const
	{
		return m_already_set;
	}

private:
	bool &m_flag;
	bool m_already_set;
};

typedef std::map<tag_block_interface *, block_list_view_node *> block_list_view_node_map;

/* Compares two elements of a block by what a column shows of them. */
class c_field_value_name_compare
{
public:
	c_field_value_name_compare(block_field_extractor_base *extractor, tag_field const *field, long field_offset, bool ascending) :
		m_ascending(ascending)
	{
		long count = extractor->get_count();

		for (long index = 0; index < count; index++)
		{
			CString name;

			extractor->get_field_value_name(index, field, field_offset, name.GetBuffer(k_maximum_field_value_name_length), k_maximum_field_value_name_length);
			name.ReleaseBuffer();
			m_names.push_back(name);
		}
	}

	bool operator()(long a, long b) const
	{
		return m_ascending ? m_names.at(a) < m_names.at(b) : m_names.at(a) > m_names.at(b);
	}

private:
	std::vector<CString> m_names;
	bool m_ascending;
};

/* Finds the order in which the elements of a block are shown. */
template<typename t_compare>
class c_block_sorter
{
public:
	c_block_sorter(block_field_extractor_base *extractor, t_compare const &compare) :
		m_extractor(extractor),
		m_compare(compare)
	{
	}

	void sort(array_template<long> &item_rows, array_template<long> &row_items)
	{
		row_items.resize(0);

		long count = m_extractor->get_count();

		for (long item_index = 0; item_index < count; item_index++)
		{
			if (m_extractor->can_display_element(item_index))
			{
				row_items.add_element(&item_index);
			}
		}

		std::stable_sort(row_items.begin(), row_items.end(), m_compare);

		item_rows.resize_fill(m_extractor->get_count(), 0);
		std::fill(item_rows.begin(), item_rows.end(), NONE);

		long row_count = row_items.size();

		for (long row_index = 0; row_index < row_count; row_index++)
		{
			long item_index = row_items.element(row_index);

			if (item_index != NONE)
			{
				item_rows.element(item_index) = row_index;
			}
		}
	}

private:
	block_field_extractor_base *m_extractor;
	t_compare m_compare;
};

/* ---------- globals */

static block_list_view_node_map global_block_list_view_nodes;

/* ---------- code */

block_list_view_node::block_list_view_node(hierarchy_item_container *container, block_field_extractor_base *field_extractor) :
	hierarchy_contained_item(container),
	m_queued_selection(0),
	m_field_extractor(field_extractor),
	m_selected_items(0),
	m_sort_column(NONE),
	m_has_focus(false)
{
	global_block_list_view_nodes[m_field_extractor->get_tag_block()] = this;

	m_field_extractor->get_filters(&m_columns);
	m_column_widths.resize_fill(m_columns.size(), 0);
	std::fill(m_column_widths.begin(), m_column_widths.end(), k_default_column_width);

	m_saved_row = NONE;
}

block_list_view_node::~block_list_view_node()
{
	if (global_block_list_view_nodes[m_field_extractor->get_tag_block()] == this)
	{
		global_block_list_view_nodes.erase(m_field_extractor->get_tag_block());
	}
}

hierarchy_item_container *find_block_hierarchy_container(tag_block_interface *block)
{
	block_list_view_node *node = global_block_list_view_nodes[block];

	return node ? node->get_container() : NULL;
}

void block_list_view_node::update_queued_selection()
{
	m_queued_selection.resize(m_queued_item_count);

	if (m_items_deleted)
	{
		m_queued_selection.clear();
		m_items_deleted = false;
	}
}

void block_list_view_node::get_rows_from_items(bit_vector const &items, bit_vector &rows) const
{
	rows.resize(m_row_items.size());
	rows.clear();

	for (long item_index = items.first_set_flag(); item_index != NONE; item_index = items.next_set_flag(item_index))
	{
		long row_index = m_item_rows.element(item_index);

		if (row_index != NONE)
		{
			rows.set_flag(row_index, true);
		}
	}
}

void block_list_view_node::get_items_from_rows(bit_vector const &rows, bit_vector &items) const
{
	items.resize(m_field_extractor->get_count());
	items.clear();

	for (long row_index = rows.first_set_flag(); row_index != NONE; row_index = rows.next_set_flag(row_index))
	{
		items.set_flag(m_row_items.element(row_index), true);
	}
}

void block_list_view_node::remove_items(bit_vector const &deleted_items)
{
	bit_vector deleted_rows(m_row_items.size());

	deleted_rows.clear();

	long item_count = m_item_rows.size();
	long deleted_count = 0;
	long index;

	for (index = 0; index < item_count; index++)
	{
		long row_index = m_item_rows.element(index);

		if (deleted_items.get_flag(index))
		{
			deleted_count++;

			if (row_index != NONE)
			{
				deleted_rows.set_flag(row_index, true);
			}
		}
		else if (row_index != NONE)
		{
			m_row_items.element(row_index) -= deleted_count;
		}
	}

	for (index = deleted_items.last_set_flag(); index != NONE; index = deleted_items.prev_set_flag(index))
	{
		m_item_rows.delete_element(index);
	}

	for (index = deleted_rows.last_set_flag(); index != NONE; index = deleted_rows.prev_set_flag(index))
	{
		m_row_items.delete_element(index);
	}

	long row_count = m_row_items.size();

	for (index = 0; index < row_count; index++)
	{
		m_item_rows.element(m_row_items.element(index)) = index;
	}
}

long block_list_view_node::add_item(long item_index)
{
	long row_index = m_row_items.size();

	m_item_rows.add_element(&row_index);
	m_row_items.add_element(&item_index);

	return row_index;
}

void block_list_view_node::set_selection(CTreelistviewView &view, long focus_index, bit_vector const &items)
{
	c_updating_lock lock(m_updating);

	if (!lock.already_set())
	{
		get_rows_from_items(items, m_queued_selection);
		m_queued_item_count = m_queued_selection.size();
		m_selection_queued = false;

		int focused_row = view.m_list_view.GetNextItem(NONE, LVNI_FOCUSED);

		if (focused_row != NONE)
		{
			view.m_list_view.SetItemState(focused_row, 0, LVIS_FOCUSED);
		}

		if (focus_index != NONE)
		{
			long row_index = m_item_rows.element(focus_index);

			if (row_index != NONE)
			{
				view.m_list_view.SetItemState(row_index, LVIS_FOCUSED, LVIS_FOCUSED);
			}
		}

		bit_vector rows_to_select(m_queued_selection);

		for (int row_index = view.m_list_view.GetNextItem(NONE, LVNI_SELECTED); row_index != NONE; row_index = view.m_list_view.GetNextItem(NONE, LVNI_SELECTED))
		{
			if (rows_to_select.get_flag(row_index))
			{
				rows_to_select.set_flag(row_index, false);
			}
			else
			{
				view.m_list_view.SetItemState(row_index, 0, LVIS_SELECTED);
			}
		}

		for (long selected_row = m_queued_selection.first_set_flag(); selected_row != NONE; selected_row = m_queued_selection.next_set_flag(selected_row))
		{
			view.m_list_view.SetItemState(selected_row, LVIS_SELECTED, LVIS_SELECTED);
		}
	}

	bit_vector selected_rows;

	get_rows_from_items(items, selected_rows);
	validate_list_selection_state(view.m_list_view, selected_rows);
}

void block_list_view_node::sort_items()
{
	m_row_items.clear();
	m_item_rows.clear();

	if (m_sort_column == NONE)
	{
		long count = m_field_extractor->get_count();

		for (long item_index = 0; item_index < count; item_index++)
		{
			if (m_field_extractor->can_display_element(item_index))
			{
				m_row_items.add_element(&item_index);
			}
		}

		m_item_rows.resize_fill(m_field_extractor->get_count(), 0);
		std::fill(m_item_rows.begin(), m_item_rows.end(), NONE);

		long row_count = m_row_items.size();

		for (long row_index = 0; row_index < row_count; row_index++)
		{
			m_item_rows.element(m_row_items.element(row_index)) = row_index;
		}
	}
	else
	{
		s_field_filter const &column = m_columns.element(m_sort_column);
		c_block_sorter<c_field_value_name_compare> sorter(m_field_extractor, c_field_value_name_compare(m_field_extractor, column.field, column.offset, true));

		sorter.sort(m_item_rows, m_row_items);
	}
}

void block_list_view_node::rebuild_list(CTreelistviewView &view, bool restore_selection)
{
	{
		c_updating_lock lock(m_updating);

		sort_items();

		long row_count = m_row_items.size();
		long old_row_count = view.m_list_view.GetItemCount();
		long common_row_count = MIN(old_row_count, row_count);
		long column_count = view.m_list_view.GetHeader().GetItemCount();
		long row_index;

		view.m_list_view.SetItemCount(row_count);

		for (row_index = old_row_count; row_index > row_count; )
		{
			view.m_list_view.DeleteItem(--row_index);
		}

		for (row_index = 0; row_index < common_row_count; row_index++)
		{
			for (long column_index = 0; column_index < column_count; column_index++)
			{
				view.m_list_view.SetItem(row_index, column_index, LVIF_TEXT, LPSTR_TEXTCALLBACK, 0, 0, 0, 0);
			}
		}

		for (row_index = old_row_count; row_index < row_count; row_index++)
		{
			view.m_list_view.InsertItem(row_index, LPSTR_TEXTCALLBACK, I_IMAGECALLBACK);
		}
	}

	if (restore_selection)
	{
		set_selection(view, global_editor_facade->get_current_focus_index(), global_editor_facade->get_current_selection());
	}

	/* the rows can be moved only if they are the elements of the block in their order */
	view.m_list_view.allow_drag(m_sort_column == NONE && m_can_reorder && m_row_items.size() == m_item_rows.size());
}

void block_list_view_node::on_node_set_focus(CTreelistviewView &view)
{
	m_has_focus = true;
	m_field_extractor->reset();
	m_field_extractor->verify();

	long column_count = m_columns.size();
	long fixed_column_count = 0;

	for (long column_index = 0; column_index < column_count; column_index++)
	{
		s_field_filter const &column = m_columns.element(column_index);
		char name[k_maximum_column_name_length];
		int position;

		field_information::unpack_name_field(name, column.field->name, sizeof(name), NONE);

		if (column.priority < 0)
		{
			position = fixed_column_count++;
		}
		else
		{
			position = view.m_list_view.GetHeader().GetItemCount();
		}

		position = view.m_list_view.InsertColumn(position, name, LVCFMT_LEFT, m_column_widths.element(column_index), column_index);

		HDITEM header_item;

		header_item.mask = HDI_LPARAM;
		header_item.lParam = column_index + 1;
		view.m_list_view.GetHeader().SetItem(position, &header_item);
	}

	if (m_selected_items.size() != m_field_extractor->get_count())
	{
		m_selected_items.resize(m_field_extractor->get_count());
		m_selected_items.clear();
	}

	m_updating = false;
	m_selection_queued = false;
	m_items_deleted = false;
	m_queued_item_count = 0;
	m_queued_selection.resize(0);
	m_can_reorder = true;

	rebuild_list(view, false);

	long row_index = m_saved_row < 0 ? 0 : MIN(m_saved_row, view.m_list_view.GetItemCount() - 1);

	if (row_index == m_saved_row)
	{
		view.m_list_view.SetItemState(m_saved_row, LVIS_FOCUSED | LVIS_SELECTED, LVIS_FOCUSED | LVIS_SELECTED);
		m_saved_row = NONE;
	}
}

void block_list_view_node::on_node_lose_focus(CTreelistviewView &view)
{
	m_has_focus = false;
	m_saved_row = view.m_list_view.GetNextItem(NONE, LVNI_FOCUSED | LVNI_SELECTED);
	view.m_list_view.DeleteAllItems();

	for (long header_index = view.m_list_view.GetHeader().GetItemCount() - 1; header_index >= 0; header_index--)
	{
		HDITEM header_item;

		header_item.mask = HDI_WIDTH | HDI_LPARAM;
		view.m_list_view.GetHeader().GetItem(header_index, &header_item);

		long column_index = header_item.lParam - 1;

		if (m_column_widths.is_valid_index(column_index))
		{
			m_column_widths.element(column_index) = header_item.cxy;
			view.m_list_view.DeleteColumn(header_index);
		}
	}

	m_selected_items.resize(0);
	m_queued_selection.resize(0);
	m_queued_item_count = 0;
	m_item_rows.clear();
	m_row_items.clear();
}

void block_list_view_node::on_item_get_disp_info(CTreelistviewView &view, LVITEM &item)
{
	if (item.iItem != NONE)
	{
		long item_index = m_row_items.element(item.iItem);

		if (item_index == PIN(item_index, 0, m_field_extractor->get_count() - 1))
		{
			if ((item.mask & LVIF_TEXT) != 0 && item.pszText != LPSTR_TEXTCALLBACK)
			{
				HDITEM header_item;

				header_item.mask = HDI_LPARAM;

				if (view.m_list_view.GetHeader().GetItem(item.iSubItem, &header_item))
				{
					long column_index = header_item.lParam - 1;

					if (column_index == NONE)
					{
						m_field_extractor->get_name(item_index, item.pszText, item.cchTextMax);
					}
					else
					{
						s_field_filter const &column = m_columns.element(column_index);

						m_field_extractor->get_field_value_name(item_index, column.field, column.offset, item.pszText, item.cchTextMax);

						if (item.cchTextMax > 0 && item.pszText[0] == '~')
						{
							item.pszText[0] = ' ';
						}
					}
				}

				item.mask |= LVIF_DI_SETITEM;
			}

			if ((item.mask & LVIF_IMAGE) != 0 && item.iImage == I_IMAGECALLBACK)
			{
				item.iImage = m_selected_items.get_flag(item_index) ? 1 : 0;
			}
		}
	}
}

void block_list_view_node::on_update(CTreelistviewView &view, bit_vector const &selected_items)
{
	{
		bit_vector selected_rows;

		get_rows_from_items(selected_items, selected_rows);
		validate_list_selection_state(view.m_list_view, selected_rows);
	}

	for (int row_index = view.m_list_view.GetNextItem(NONE, LVNI_SELECTED); row_index != NONE; row_index = view.m_list_view.GetNextItem(row_index, LVNI_SELECTED))
	{
		long column_count = view.m_list_view.GetHeader().GetItemCount();

		for (long column_index = 0; column_index < column_count; column_index++)
		{
			view.m_list_view.SetItem(row_index, column_index, LVIF_TEXT, LPSTR_TEXTCALLBACK, 0, 0, 0, 0);
		}
	}
}

void block_list_view_node::on_new_item(CTreelistviewView &view, new_item_transaction const &transaction)
{
	view.m_list_view.InsertItem(add_item(transaction.new_index), LPSTR_TEXTCALLBACK, I_IMAGECALLBACK);
	m_selected_items.insert(transaction.new_index, false);
}

void block_list_view_node::on_delete_item(CTreelistviewView &view, delete_item_transaction const &transaction)
{
	bit_vector deleted_rows;

	get_rows_from_items(transaction.deleted_items, deleted_rows);
	validate_list_selection_state(view.m_list_view, deleted_rows);
	remove_items(transaction.deleted_items);

	for (int row_index = view.m_list_view.GetNextItem(NONE, LVNI_SELECTED); row_index != NONE; row_index = view.m_list_view.GetNextItem(NONE, LVNI_SELECTED))
	{
		view.m_list_view.DeleteItem(row_index);
	}

	dynamic_array_wrapper<long> marked_items;

	for (long item_index = m_selected_items.first_set_flag(); item_index != NONE; item_index = m_selected_items.next_set_flag(item_index))
	{
		marked_items.push_back(item_index);
	}

	m_selected_items.resize(transaction.deleted_items.size() - transaction.deleted_items.set_flag_count());
	m_selected_items.clear();

	if (marked_items.size())
	{
		long count = marked_items.size();
		long i;

		for (i = 0; i < count; i++)
		{
			long marked_item = marked_items[i];

			if (transaction.deleted_items.get_flag(marked_item))
			{
				marked_items[i] = NONE;
			}
			else
			{
				long deleted_count = transaction.deleted_items.set_flag_count_range(0, marked_item);

				marked_items[i] = marked_item - deleted_count;
			}
		}

		for (i = 0; i < count; i++)
		{
			long marked_item = marked_items[i];

			if (marked_item != NONE)
			{
				m_selected_items.set_flag(marked_item, true);
			}
		}
	}
}

void block_list_view_node::on_select_item(CTreelistviewView &view, select_item_transaction const &transaction)
{
	set_selection(view, transaction.focus_index, transaction.current_selected_items);
}

void block_list_view_node::on_invalidate_items(CTreelistviewView &view, invalidate_item_transaction const &transaction)
{
	if (m_has_focus)
	{
		bit_vector changed_items(m_selected_items);

		changed_items.resize(transaction.items.size());
		changed_items ^= transaction.items;

		for (long item_index = changed_items.first_set_flag(); item_index != NONE; item_index = changed_items.next_set_flag(item_index))
		{
			long row_index = m_item_rows.element(item_index);

			if (row_index != NONE)
			{
				view.m_list_view.SetItem(row_index, 0, LVIF_IMAGE, NULL, I_IMAGECALLBACK, 0, 0, 0);
			}
		}
	}

	m_selected_items = transaction.items;
}

void block_list_view_node::on_refresh_manually(CTreelistviewView &view)
{
	c_updating_lock lock(m_updating);

	if (!lock.already_set() && m_selection_queued)
	{
		long focus_index = view.m_list_view.GetNextItem(NONE, LVNI_FOCUSED);

		update_queued_selection();
		validate_list_selection_state(view.m_list_view, m_queued_selection);

		bit_vector selected_items;

		get_items_from_rows(m_queued_selection, selected_items);

		if (focus_index != NONE)
		{
			focus_index = m_row_items.element(focus_index);
		}

		global_hierarchy_facade_interface->set_selection_direct(focus_index, selected_items);
		m_selection_queued = false;
	}
}

void block_list_view_node::on_list_view_notify(CTreelistviewView &view, NMHDR *notification, LRESULT &result, BOOL &handled)
{
	handled = TRUE;

	switch (notification->code)
	{
		case LVN_ITEMCHANGED:
		{
			NMLISTVIEW const *change = (NMLISTVIEW const *)notification;
			c_updating_lock lock(m_updating);

			if (!lock.already_set() && (change->uChanged & LVIF_STATE) != 0 && ((change->uNewState ^ change->uOldState) & LVIS_SELECTED) != 0)
			{
				update_queued_selection();

				if (change->iItem == NONE)
				{
					if ((change->uNewState & LVIS_SELECTED) != 0)
					{
						m_queued_selection.set();
					}
					else
					{
						m_queued_selection.clear();
					}
				}
				else
				{
					m_queued_selection.set_flag(change->iItem, (change->uNewState & LVIS_SELECTED) != 0);
				}

				if (!m_selection_queued)
				{
					view.request_refresh();
				}

				m_selection_queued = true;
			}
			break;
		}

		case LVN_KEYDOWN:
		{
			if (((NMLVKEYDOWN *)notification)->wVKey == VK_F5)
			{
				rebuild_list(view, true);
			}
			else
			{
				handled = FALSE;
			}
			break;
		}

		case LVN_COLUMNCLICK:
		{
			HDITEM header_item;

			header_item.mask = HDI_LPARAM;

			if (view.m_list_view.GetHeader().GetItem(((NMLISTVIEW *)notification)->iSubItem, &header_item))
			{
				m_sort_column = header_item.lParam - 1;
				rebuild_list(view, true);
			}
			break;
		}

		case LVN_DELETEALLITEMS:
		{
			m_queued_item_count = 0;
			m_queued_selection.resize(0);
			result = TRUE;
			break;
		}

		case LVN_DELETEITEM:
		{
			m_queued_item_count--;
			m_items_deleted = true;
			break;
		}

		case LVN_INSERTITEM:
		{
			m_queued_item_count++;
			break;
		}

		default:
		{
			handled = FALSE;
			break;
		}
	}
}
