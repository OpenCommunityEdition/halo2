/* ---------- headers */

#include "stdafx.h"
#include <map>
#include "cseries/cseries.h"
#include "guerilla/tag_function_information_handler.h"
#include "editor/function_editor_definitions.h"
#include "guerilla/edit_grid_field_format.h"
#include "guerilla/edit_grid_field_renderer.h"
#include "guerilla/edit_grid_ui_state.h"
#include "guerilla/function_grid_field_editor.h"
#include "guerilla/function_tag_information.h"
#include "guerilla/GridCtrl.h"
#include "math/color_math.h"
#include "tag_files/tag_group_template_definitions.h"
#include "tool/tag_block_format_element.h"
#include "toolbox/file_parser.h"
#include "toolbox/tag_helpers.h"

/* ---------- constants */

#undef THIS_FILE
#define THIS_FILE ".\\tag_function_information_handler.cpp"

enum
{
	k_function_cell_hit_parts = 0x7f              /* the last part is only a text */
};

#define FIELD_DELIMITER '#'
#define VALUE_DELIMITER ','

/* ---------- classes */

/* a field that the editor of a function shows; its address does not depend on the element of a block */
class c_function_field_information : public field_information
{
public:
	c_function_field_information(tag_field const* field, void* address, tag_information* tag_info) :
		field_information(NULL, field, NONE, tag_field_size(field), address, tag_info)
	{
	}

	virtual void reset_address(void* element_address)
	{
	}
};

/* goes through all the fields of an element and of the blocks in it */
template<typename type>
class c_tag_field_walker
{
public:
	virtual void handle_field(tag_block const* block, tag_field const* field, void const* address, void const* element) = 0;

	void walk(tag_block const* block, tag_field const* fields, void const* address, void const* element)
	{
		c_tag_field_scanner scanner(fields, address);

		scanner.add_all_scan_types();
		while (scanner.next())
		{
			handle_field(block, scanner.field(), scanner.address(), element);
			if (scanner.type() == _field_block)
			{
				tag_block const* child_block = static_cast<tag_block const*>(scanner.address());

				for (long element_index = 0; element_index < child_block->count; element_index++)
				{
					void const* child_element = tag_block_get_element(child_block, element_index);

					walk(child_block, child_block->definition->current_field_set->field_ptr, child_element, child_element);
				}
			}
		}
	}
};

/* writes the fields, each with FIELD_DELIMITER behind it */
class c_tag_exporter : public c_tag_field_walker<c_tag_exporter>
{
public:
	c_tag_exporter(long tag_index) :
		m_tag_index(tag_index)
	{
	}

	virtual void handle_field(tag_block const* block, tag_field const* field, void const* address, void const* element)
	{
		char buffer[256];

		format_field_with_handler(m_tag_index, field, address, element, block, buffer, sizeof(buffer), true, VALUE_DELIMITER);
		m_text += buffer;
		m_text += FIELD_DELIMITER;
	}

	CString get_text() const
	{
		return m_text;
	}

private:
	long m_tag_index;
	CString m_text;
};

/* reads what c_tag_exporter has written */
class c_tag_importer : public c_tag_field_walker<c_tag_importer>
{
public:
	c_tag_importer(char* text, unsigned long size) :
		m_parser(text, size, "#")
	{
	}

	virtual void handle_field(tag_block const* block, tag_field const* field, void const* address, void const* element)
	{
		m_parser.advance_line();
		parse_field(field, &m_parser, const_cast<void*>(address));
	}

	file_parser* get_parser()
	{
		return &m_parser;
	}

private:
	safe_file_parser m_parser;
};

/* the functions, custom fields with the id 'fned' */
class c_function_information_handler : public c_field_information_handler
{
public:
	virtual void parse(tag_field const* field, file_parser* parser, void* address);
	virtual char* format(long tag_index, tag_field const* field, void const* data, void const* parent_element, tag_block const* parent_block, char* buffer, long buffer_size, bool verbose, char separator);
	virtual long get_height(CGridCtrl* grid, CGridCellBase* cell, void const* data, unsigned long render_flags);
	virtual long hit_test(edit_grid_ui_state* ui_state, long row, long column, void* data, CRect const& cell_rect, CPoint point, long button, unsigned long render_flags);
	virtual void draw(CDC* dc, CRect const& cell_rect, long row, long column, void* data, edit_grid_ui_state* ui_state, unsigned long render_flags);
	virtual bool get_background_color(tag_field const* field, COLORREF* bk_color, long row, long column, void* data, edit_grid_ui_state* ui_state);

	virtual bool handles_field(tag_field const* field)
	{
		return field->id == 'fned';
	}

	virtual unsigned long get_field_id()
	{
		return 'fned';
	}
};

/* ---------- globals */

static std::multimap<unsigned long, c_field_information_handler*> g_field_information_handlers;

extern tag_struct_definition mapping_function;

static c_function_information_handler g_function_information_handler;

/* ---------- code */

c_function_tag_information::c_function_tag_information(c_function_editor_definition* function_editor, c_function_definition* function) :
	m_function_editor(function_editor),
	m_function(function)
{
	s_tag_template_parameter parameter;

	tag_template_build_function_parameter("", function_editor, &parameter);
	m_function_field.type = parameter.type;
	m_function_field.id = parameter.id;
	m_function_field.name = "function";
	m_function_field.definition = parameter.definition;
}

bool c_function_tag_information::create_tag_fields_recursive(block_information* parent_field, field_information** first_created_field, tag_field* fields, void* address)
{
	m_function_editor->initialize();

	*first_created_field = new c_function_field_information(&m_function_field, m_function, this);
	first_created_field = &(*first_created_field)->next_field;

	long parameter_count = m_function_editor->get_miscellaneous_parameter_count(m_function);

	for (long parameter_index = 0; parameter_index < parameter_count; parameter_index++)
	{
		s_function_miscellaneous_value_definition value_definition;

		if (m_function_editor->get_miscellaneous_parameter_definition(m_function, parameter_index, &value_definition))
		{
			*first_created_field = new c_function_field_information(value_definition.field, const_cast<void*>(value_definition.address), this);
			first_created_field = &(*first_created_field)->next_field;
		}
	}

	return true;
}

/* the text is what format() writes, or 'fngr', a command of the grid and its values */
void c_function_information_handler::parse(tag_field const* field, file_parser* parser, void* address)
{
	enum
	{
		_command_color_0 = 1,
		_command_color_3 = 4,
		_command_range_parameter = 6,
		_command_constants
	};

	c_function_editor_definition* function_editor = static_cast<c_function_editor_definition*>(const_cast<void*>(field->definition));
	c_function_definition* function = static_cast<c_function_definition*>(address);
	unsigned long tag;

	parser->get_tag(&tag, VALUE_DELIMITER);
	if (tag == 'fncp')
	{
		CString text;

		parser->get_string(text.GetBuffer(1024), 1024, '\0');
		text.ReleaseBuffer();

		c_tag_importer importer(text.GetBuffer(1024), 1024);
		file_parser* field_parser = importer.get_parser();

		importer.walk(NULL, mapping_function.struct_block_definition->current_field_set->field_ptr, function, NULL);
		function->verify_data();

		while (field_parser->try_to_advance_line())
		{
			char field_name[128];

			field_parser->get_string(field_name, sizeof(field_name), VALUE_DELIMITER);

			long parameter_count = function_editor->get_miscellaneous_parameter_count(function);

			for (long parameter_index = 0; parameter_index < parameter_count; parameter_index++)
			{
				s_function_miscellaneous_value_definition value_definition;

				if (function_editor->get_miscellaneous_parameter_definition(function, parameter_index, &value_definition))
				{
					char name[128];

					field_information::unpack_name_field(name, value_definition.field->name, sizeof(name), NONE);
					if (strncmp(name, field_name, strlen(field_name)) == 0)
					{
						try
						{
							parse_field(value_definition.field, field_parser, const_cast<void*>(value_definition.address));
						}
						catch (...)
						{
						}
					}
				}
			}
		}
	}
	else if (tag == 'fngr')
	{
		long command;

		parser->get_long_integer(&command, VALUE_DELIMITER);
		switch (command)
		{
		case _command_color_0:
		case _command_color_0 + 1:
		case _command_color_0 + 2:
		case _command_color_3:
			if (function->get_function_type() == c_function_definition::_function_type_constant && function->get_color_graph_type())
			{
				long color;

				parser->get_long_integer(&color, '\t');
				function->set_color(command - _command_color_0, color);
			}
			break;
		case _command_range_parameter:
			if (function_editor)
			{
				char parameter_string[256];
				long value_index;

				parser->get_string(parameter_string, sizeof(parameter_string), VALUE_DELIMITER);
				parser->get_long_integer(&value_index, VALUE_DELIMITER);
				function_editor->initialize();
				function_editor->set_function_parameter_value_index(function, _function_parameter_range, parameter_string, value_index);
			}
			break;
		case _command_constants:
			if (function->get_function_type() == c_function_definition::_function_type_constant && !function->get_color_graph_type())
			{
				long constant_count;
				real constant;

				parser->get_long_integer(&constant_count, VALUE_DELIMITER);
				function->set_ranged(constant_count == 2);
				parser->get_real(&constant, VALUE_DELIMITER);
				function->set_constant(0, constant);
				if (constant_count == 2)
				{
					parser->get_real(&constant, VALUE_DELIMITER);
					function->set_constant(1, constant);
				}
			}
			break;
		default:
			match_unreachable(THIS_FILE, 341);
			break;
		}
	}
}

char* c_function_information_handler::format(long tag_index, tag_field const* field, void const* data, void const* parent_element, tag_block const* parent_block, char* buffer, long buffer_size, bool verbose, char separator)
{
	if (data)
	{
		c_function_editor_definition* function_editor = static_cast<c_function_editor_definition*>(const_cast<void*>(field->definition));
		c_function_definition* function = static_cast<c_function_definition*>(const_cast<void*>(data));
		c_tag_exporter exporter(tag_index);

		exporter.walk(parent_block, mapping_function.struct_block_definition->current_field_set->field_ptr, data, parent_element);

		CString text = exporter.get_text();
		char tag_string[5];

		csnzprintf(buffer, buffer_size, "%s,%s", tag_to_string('fncp', tag_string), static_cast<char const*>(text));

		long parameter_count = function_editor->get_miscellaneous_parameter_count(function);

		for (long parameter_index = 0; parameter_index < parameter_count; parameter_index++)
		{
			s_function_miscellaneous_value_definition value_definition;

			if (function_editor->get_miscellaneous_parameter_definition(function, parameter_index, &value_definition))
			{
				char name[128];
				char value[256];

				field_information::unpack_name_field(name, value_definition.field->name, sizeof(name), NONE);
				format_field_with_handler(tag_index, value_definition.field, value_definition.address, parent_element, parent_block, value, sizeof(value), true, VALUE_DELIMITER);
				csnzappendf(buffer, buffer_size, "#%s,%s", name, value);
			}
		}
	}
	else
	{
		csstrnzcpy(buffer, "", buffer_size);
	}

	return buffer;
}

long c_function_information_handler::get_height(CGridCtrl* grid, CGridCellBase* cell, void const* data, unsigned long render_flags)
{
	c_function_definition const* function = static_cast<c_function_definition const*>(data);

	if (function)
	{
		temporary[0] = '\0';

		long count = function->get_color_count() ? function->get_color_count() : function->get_graph_count();

		for (long i = 0; i < count; i++)
		{
			csstrnzcat(temporary, i ? "0\n" : "0", sizeof(temporary));
		}

		return cell->GetTextExtent(0, 0, temporary).cy;
	}

	return cell->GetTextExtent(0, 0, "0").cy;
}

bool c_function_information_handler::get_background_color(tag_field const* field, COLORREF* bk_color, long row, long column, void* data, edit_grid_ui_state* ui_state)
{
	c_function_definition* function = static_cast<c_function_definition*>(data);

	match_assert(THIS_FILE, 451, bk_color);

	// other functions than constants cannot be edited in the grid
	if (column >= 0 && (!function || function->get_function_type() == c_function_definition::_function_type_constant))
	{
		*bk_color = GetSysColor(COLOR_WINDOW);
	}
	else
	{
		*bk_color = RGB(
			PIN(global_real_rgb_salmon->red * 255.0f, 0.0f, 255.0f),
			PIN(global_real_rgb_salmon->green * 255.0f, 0.0f, 255.0f),
			PIN(global_real_rgb_salmon->blue * 255.0f, 0.0f, 255.0f));
	}

	return true;
}

/* the name of what was chosen for a parameter */
static CString get_function_value_name(long tag_index, s_function_value_definition const* value_definition, char const* value_string, long value_index)
{
	CString name;

	switch (value_definition->type)
	{
	case _function_value_block_index:
		format_block_element_name(tag_index, static_cast<tag_block const*>(value_definition->definition), value_index, name.GetBuffer(256), 256);
		name.ReleaseBuffer();
		break;
	case _function_value_enum:
	{
		enum_definition const* definition = static_cast<enum_definition const*>(value_definition->definition);

		name = PIN(value_index, 0, definition->count - 1) == value_index ? definition->strings[value_index] : "BAD";
		break;
	}
	case _function_value_string - 1:
	case _function_value_string:
		name = value_string;
		break;
	}

	return name;
}

void c_function_information_handler::draw(CDC* dc, CRect const& cell_rect, long row, long column, void* data, edit_grid_ui_state* ui_state, unsigned long render_flags)
{
	CRect text_rect(cell_rect);
	tag_field const* field = ui_state->get_field_info(row)->field;
	long tag_index = ui_state->get_tag_index_from_column(column);
	c_function_definition* function = static_cast<c_function_definition*>(data);
	bool enabled = !TEST_FLAG(render_flags, _field_render_read_only_bit) || !ui_state->is_cell_read_only(row, column);

	if (enabled || function)
	{
		CRect button_rect(text_rect);

		button_rect.left = button_rect.right - button_rect.Height();
		text_rect.right -= button_rect.Height();
		dc->DrawFrameControl(button_rect, DFC_BUTTON, DFCS_BUTTONPUSH);
		dc->DrawText("f()", button_rect, DT_CENTER | DT_VCENTER);
	}

	if (function)
	{
		c_function_editor_definition* function_editor = static_cast<c_function_editor_definition*>(const_cast<void*>(field->definition));

		if (function_editor)
		{
			function_editor->initialize();
		}

		CRect part_rects[k_function_cell_part_count];

		get_function_cell_layout(tag_index, function_editor, function, cell_rect, render_flags, part_rects);

		switch (function->get_function_type())
		{
		case c_function_definition::_function_type_constant:
			if (function->get_color_count())
			{
				CString text;
				long color_count = function->get_color_count();

				switch (color_count)
				{
				case 1:
					text = "color: ";
					break;
				case 2:
					text = "start:\nend:";
					break;
				case 3:
					text = "start:\n\nend:";
					break;
				case 4:
					text = "start:\n\n\nend:";
					break;
				}
				dc->DrawText(text, -1, part_rects[_function_cell_part_graph], 0);

				for (long color_index = 0; color_index < color_count; color_index++)
				{
					real_rgb_color color;

					pixel32_to_real_rgb_color(function->get_color(color_index), &color);
					render_rgb_color(dc, part_rects[_function_cell_part_first_color + color_index], &color);
				}
			}
			else
			{
				CString text;

				switch (function->get_graph_count())
				{
				case 1:
					text.Format("value: %.2f", function->get_clamp_range_min());
					break;
				case 2:
					text.Format("start: %.2f\nend:   %.2f", function->get_clamp_range_min(), function->get_clamp_range_max());
					break;
				}
				dc->DrawText(text, -1, part_rects[_function_cell_part_graph], 0);
			}
			break;
		default:
			dc->DrawText("<function data goes here>", -1, text_rect, 0);
			break;
		}

		if (function_editor && function_editor->function_parameter_valid(tag_index, function, _function_parameter_range) && (enabled || function->get_graph_count() == 2))
		{
			CSize text_size = dc->GetTextExtent("0");
			CRect ranged_rect(part_rects[_function_cell_part_ranged_button]);

			ranged_rect.bottom = ranged_rect.top + MIN(cell_rect.Height(), text_size.cy);
			ranged_rect.right = ranged_rect.left + MIN(ranged_rect.Height(), ranged_rect.Width());
			dc->DrawFrameControl(ranged_rect, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_FLAT | (function->get_ranged() ? DFCS_CHECKED : 0));

			CString text("range: ");
			s_function_value_definition value_definition;
			char value_string[256];
			long value_index;

			if (function_editor->get_parameter_definition(tag_index, function, _function_parameter_range, &value_definition) &&
				function_editor->get_function_parameter_value_index(tag_index, function, _function_parameter_range, value_string, sizeof(value_string), &value_index))
			{
				text += get_function_value_name(tag_index, &value_definition, value_string, value_index);
			}
			dc->DrawText(text, -1, part_rects[_function_cell_part_range_input], 0);

			if (enabled && function_editor->get_parameter_definition(tag_index, function, _function_parameter_range, &value_definition) && value_definition.definition)
			{
				CRect scroll_rect(part_rects[_function_cell_part_range_input]);

				scroll_rect.bottom = scroll_rect.top + MIN(cell_rect.Height(), text_size.cy);
				scroll_rect.left = scroll_rect.right - MIN(scroll_rect.Height(), scroll_rect.Width());
				dc->DrawFrameControl(scroll_rect, DFC_SCROLL, DFCS_SCROLLDOWN);
			}
		}
	}
}

/* the part of the cell under a point, or NONE */
long c_function_information_handler::hit_test(edit_grid_ui_state* ui_state, long row, long column, void* data, CRect const& cell_rect, CPoint point, long button, unsigned long render_flags)
{
	long tag_index = ui_state->get_tag_index_from_column(column);
	c_function_editor_definition* function_editor = static_cast<c_function_editor_definition*>(const_cast<void*>(ui_state->get_field_info(row)->field->definition));
	CRect part_rects[k_function_cell_part_count];
	long part_index;

	get_function_cell_layout(tag_index, function_editor, static_cast<c_function_definition*>(data), cell_rect, render_flags, part_rects);
	for (part_index = 0; part_index < k_function_cell_part_count; part_index++)
	{
		if (TEST_FLAG(k_function_cell_hit_parts, part_index) && PtInRect(&part_rects[part_index], point))
		{
			break;
		}
	}

	return part_index == k_function_cell_part_count ? NONE : part_index;
}

c_field_information_handler* c_field_information_handler::find_handler(tag_field const* field)
{
	typedef std::multimap<unsigned long, c_field_information_handler*> handler_map;

	c_field_information_handler* result = NULL;

	if (g_field_information_handlers.empty())
	{
		for (c_startup_list_datum<c_field_information_handler>* datum = g_first; datum; datum = datum->m_next)
		{
			c_field_information_handler* handler = static_cast<c_field_information_handler*>(datum);

			g_field_information_handlers.insert(handler_map::value_type(handler->get_field_id(), handler));
		}
	}

	if (!g_field_information_handlers.empty())
	{
		std::pair<handler_map::iterator, handler_map::iterator> range = g_field_information_handlers.equal_range(field->id);

		for (handler_map::iterator iter = range.first, end = range.second; iter != end; ++iter)
		{
			if (iter->second->handles_field(field))
			{
				result = iter->second;
				break;
			}
		}
	}

	return result;
}
