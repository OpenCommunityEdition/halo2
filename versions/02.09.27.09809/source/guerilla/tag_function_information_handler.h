#ifndef __TAG_FUNCTION_INFORMATION_HANDLER_H__
#define __TAG_FUNCTION_INFORMATION_HANDLER_H__
#pragma once

/* ---------- headers */

#include "tag_files/tag_groups.h"

/* ---------- forward declarations */

class CDC;
class CGridCellBase;
class CGridCtrl;
class CPoint;
class c_function_definition;
class edit_grid_tag_info;
class edit_grid_ui_state;
class file_parser;

/* ---------- classes */

/* every object of the type is in a list from the start of the program */
template<typename type>
class c_startup_list_datum
{
public:
	c_startup_list_datum() :
		m_previous(NULL)
	{
		if (g_first)
		{
			g_first->m_previous = this;
		}
		m_next = g_first;
		g_first = this;
	}

	~c_startup_list_datum()
	{
		if (m_previous)
		{
			m_previous->m_next = m_next;
		}
		if (g_first == this)
		{
			g_first = NULL;
		}
	}

protected:
	c_startup_list_datum* m_next;
	c_startup_list_datum* m_previous;

	static c_startup_list_datum* g_first;
};

template<typename type>
c_startup_list_datum<type>* c_startup_list_datum<type>::g_first;

/* reads, writes and shows the custom fields of one id */
class c_field_information_handler : public c_startup_list_datum<c_field_information_handler>
{
public:
	virtual void parse(tag_field const* field, file_parser* parser, void* address) = 0;
	virtual char* format(long tag_index, tag_field const* field, void const* data, void const* parent_element, tag_block const* parent_block, char* buffer, long buffer_size, bool verbose, char separator) = 0;
	virtual long get_height(CGridCtrl* grid, CGridCellBase* cell, void const* data, unsigned long render_flags) = 0;
	virtual long hit_test(edit_grid_tag_info* tag_info, long row, long column, c_function_definition* function, RECT const* rect, CPoint point, bool verbose, unsigned char flags) = 0;
	virtual void draw(CDC* dc, RECT* rect, long row, long column, c_function_definition* function, edit_grid_tag_info* tag_info, unsigned char flags) = 0;
	virtual bool get_background_color(tag_field const* field, COLORREF* bk_color, long row, long column, void* data, edit_grid_ui_state* ui_state) = 0;
	virtual bool handles_field(tag_field const* field) = 0;
	virtual unsigned long get_field_id() = 0;

	static c_field_information_handler* find_handler(tag_field const* field);
};

#endif // __TAG_FUNCTION_INFORMATION_HANDLER_H__
