/* ---------- headers */

#include "cseries/cseries.h"
#include "tool/tag_block_format_element.h"
#include "math/real_math.h"

/* ---------- constants */

#define THIS_FILE "tag_block_format_element.cpp"

/* ---------- globals */

std::map<tag_block_definition const *, block_name_field_data> block_element_formatter::block_name_map;

/* ---------- code */

char *tag_block_format_element(tag_block const *block, long element_index, char *string, long string_size)
{
	return block_element_formatter::format(block, element_index, string, string_size);
}

block_name_field_data const &block_element_formatter::get_name_field(tag_block_definition const *definition)
{
	std::map<tag_block_definition const *, block_name_field_data>::iterator iterator = block_name_map.find(definition);

	if (iterator == block_name_map.end())
	{
		block_name_field_data data = { NULL, 0 };
		tag_field const *field;

		for (field = definition->current_field_set->field_ptr; field->type != _field_terminator; field++)
		{
			if (field->name && strchr(field->name, '^'))
			{
				data.field = field;
				break;
			}

			data.offset += tag_field_size(field);
		}

		iterator = block_name_map.insert(std::make_pair(definition, data)).first;
	}

	return iterator->second;
}

char *block_element_formatter::format(tag_block const *block, long element_index, char *string, long string_size)
{
	block_name_field_data const &name_field = get_name_field(block->definition);

	csnzprintf(string, string_size, "%d", element_index);
	if (name_field.field)
	{
		void const *address = (byte const *)tag_block_get_element(block, element_index) + name_field.offset;

		csstrnzcat(string, " ", string_size);
		switch (name_field.field->type)
		{
		case _field_string:
		case _field_long_string:
			csstrnzcat(string, (char const *)address, string_size);
			break;

		case _field_string_id:
			csstrnzcat(string, string_id_get_string_const(*(string_id const *)address), string_size);
			break;

		case _field_enum:
		{
			enum_definition const *definition = (enum_definition const *)name_field.field->definition;
			short value = *(short const *)address;

			csstrnzcat(string, VALID_INDEX(value, definition->count) ? definition->strings[value] : "BAD", string_size);
			break;
		}

		case _field_tag_reference:
		{
			tag_reference const *reference = (tag_reference const *)address;

			csstrnzcat(string, reference->name && *reference->name ? reference->name : "NONE", string_size);
			break;
		}

		case _field_real:
		{
			char buffer[32];

			csstrnzcat(string, csnzprintf(buffer, sizeof(buffer), "%.2f", *(real const *)address), string_size);
			break;
		}

		default:
			match_unreachable(THIS_FILE, 120);
			break;
		}
	}

	return string;
}
