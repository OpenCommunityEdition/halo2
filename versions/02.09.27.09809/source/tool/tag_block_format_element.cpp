/* ---------- headers */

#include "cseries/cseries.h"
#include "tool/tag_block_format_element.h"
#include "cseries/cseries_platform.h"
#include "math/real_math.h"
#include "memory/crc.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_field_scan.h"
#include "tag_files/tag_field_values.h"

#include <stdio.h>
#include <string.h>

/* ---------- constants */

#define THIS_FILE ".\\tag_block_format_element.cpp"

#define RADIANS_TO_DEGREES 57.29578f

/* ---------- prototypes */

/* in tag_files/tag_groups.cpp */
char *format_tag_block_element(long tag_index, tag_block *block, long element_index, char *string);

/* ---------- globals */

std::map<tag_block_definition const *, block_name_field_data> block_element_formatter::block_name_map;

/* ---------- code */

char *format_field_name_with_block_reference(long tag_index, tag_field const *field, void const *data, void const *parent_element, tag_block const *parent_block, char *buffer, long buffer_size, bool verbose, char separator)
{
	field_formatter formatter(tag_index, field, data, parent_element, buffer, buffer_size, verbose, separator);

	return formatter.format_with_block_reference(parent_block);
}

block_element_formatter::t_block_name_map::iterator block_element_formatter::retrieve_block_name_field(tag_block_definition const *definition, t_block_name_map &map)
{
	t_block_name_map::iterator iterator = map.find(definition);

	if (iterator == block_name_map.end())
	{
		tag_field_scan_state state;

		tag_field_scan_state_new(&state, definition->current_field_set->field_ptr, NULL);
		tag_field_scan_state_add_all_field_types(&state);

		while (tag_field_scan(&state))
		{
			if (state.field->name && strrchr(state.field->name, '^'))
			{
				block_name_field_data name_field;

				name_field.field = state.field;
				name_field.offset = state.base_address_offset;

				std::pair<t_block_name_map::iterator, bool> insert_retval = map.insert(t_block_name_map::value_type(definition, name_field));

				match_assert(THIS_FILE, 195, insert_retval.second);
				iterator = insert_retval.first;
				break;
			}
		}
	}

	return iterator;
}

char *block_element_formatter::format(void)
{
	char *result = NULL;
	t_block_name_map::iterator iterator = retrieve_block_name_field(block->definition, block_name_map);

	if (iterator != block_name_map.end())
	{
		void const *element = tag_block_get_element(block, element_index);

		result = format_field_name_with_block_reference(tag_index, iterator->second.field, (byte const *)element + iterator->second.offset, element, block, buffer, buffer_size, false, ',');
	}

	return result;
}

char *format_block_element_name(long tag_index, tag_block const *block, long element_index, char *buffer, long buffer_size)
{
	if (!block || element_index < 0 || element_index >= block->count)
	{
		return NULL;
	}

	if (block->definition->format_block)
	{
		block->definition->format_block(tag_index, (tag_block *)block, element_index, buffer, buffer_size);
		return buffer;
	}

	block_element_formatter formatter(tag_index, block, element_index, buffer, buffer_size);

	if (!formatter.format())
	{
		format_tag_block_element(tag_index, (tag_block *)block, element_index, buffer, buffer_size);
	}

	return buffer;
}

char *field_formatter::format(void)
{
	real scale = 1.0f;

	if (!data)
	{
		csstrnzcpy(buffer, field->type == _field_explanation ? "" : " ", buffer_size);

		return buffer;
	}

	switch (field->type)
	{
		case _field_string:
		case _field_long_string:
			csstrnzcpy(buffer, (char const *)data, buffer_size);
			break;
		case _field_string_id:
		case _field_old_string_id:
		{
			char string[128];

			string_id_get_string(*(string_id const *)data, string);
			csstrnzcpy(buffer, string, buffer_size);
			break;
		}
		case _field_char_integer:
			csnzprintf(buffer, buffer_size, "%d", *(char const *)data);
			break;
		case _field_byte_flags:
		case _field_byte_block_flags:
			csnzprintf(buffer, buffer_size, "%d", *(byte const *)data);
			break;
		case _field_short_integer:
		case _field_word_flags:
		case _field_word_block_flags:
			csnzprintf(buffer, buffer_size, "%d", *(short const *)data);
			break;
		case _field_long_integer:
		case _field_long_flags:
		case _field_long_block_flags:
		case _field_rgb_color:
		case _field_argb_color:
			csnzprintf(buffer, buffer_size, "%d", *(long const *)data);
			break;
		case _field_tag:
			tag_to_string(*(unsigned long const *)data, buffer);
			break;
		case _field_char_enum:
		case _field_enum:
		case _field_long_enum:
		{
			long value = tag_field_get_enum(field, data);
			enum_definition const *definition = (enum_definition const *)field->definition;

			if (definition && value == PIN(value, 0, definition->count - 1))
			{
				csstrnzcpy(buffer, definition->strings[value], buffer_size);
			}
			else
			{
				csstrnzcpy(buffer, " ", buffer_size);
			}
			break;
		}
		case _field_point2d:
		case _field_short_integer_bounds:
			csnzprintf(buffer, buffer_size, "%d%c%d", ((short const *)data)[0], separator, ((short const *)data)[1]);
			break;
		case _field_rectangle2d:
			csnzprintf(buffer, buffer_size, "%d%c%d%c%d%c%d", ((short const *)data)[0], separator, ((short const *)data)[1], separator, ((short const *)data)[2], separator, ((short const *)data)[3]);
			break;
		case _field_angle:
			scale = RADIANS_TO_DEGREES;
		case _field_real:
			csnzprintf(buffer, buffer_size, "%.6g", scale * *(real const *)data);
			break;
		case _field_real_fraction:
			csnzprintf(buffer, buffer_size, "%.6g", *(real const *)data);
			break;
		case _field_real_euler_angles2d:
		case _field_angle_bounds:
			scale = RADIANS_TO_DEGREES;
		case _field_real_point2d:
		case _field_real_vector2d:
		case _field_real_fraction_bounds:
			csnzprintf(buffer, buffer_size, "%.6g%c%.6g", scale * ((real const *)data)[0], separator, scale * ((real const *)data)[1]);
			break;
		case _field_real_bounds:
			csnzprintf(buffer, buffer_size, "%.6g%c%.6g", tag_field_get_real(field, data, 0), separator, tag_field_get_real(field, data, 1));
			break;
		case _field_real_euler_angles3d:
			scale = RADIANS_TO_DEGREES;
		case _field_real_point3d:
		case _field_real_vector3d:
		case _field_real_plane2d:
		case _field_real_rgb_color:
		case _field_real_hsv_color:
			csnzprintf(buffer, buffer_size, "%.6g%c%.6g%c%.6g", scale * ((real const *)data)[0], separator, scale * ((real const *)data)[1], separator, scale * ((real const *)data)[2]);
			break;
		case _field_real_quaternion:
		case _field_real_plane3d:
		case _field_real_argb_color:
		case _field_real_ahsv_color:
			csnzprintf(buffer, buffer_size, "%.6g%c%.6g%c%.6g%c%.6g", ((real const *)data)[0], separator, ((real const *)data)[1], separator, ((real const *)data)[2], separator, ((real const *)data)[3]);
			break;
		case _field_tag_reference:
			if (verbose)
			{
				char group_name[5];

				csnzprintf(buffer, buffer_size, "%s%c%s", ((tag_reference const *)data)->name, separator, tag_to_string(((tag_reference const *)data)->group_tag, group_name));
			}
			else
			{
				csstrnzcpy(buffer, tag_name_strip_path(((tag_reference const *)data)->name), buffer_size);
			}
			break;
		case _field_block:
			if (verbose)
			{
				csnzprintf(buffer, buffer_size, "%s%c%d", ((tag_block const *)data)->definition->name, separator, ((tag_block const *)data)->count);
			}
			else
			{
				csnzprintf(buffer, buffer_size, "%d", ((tag_block const *)data)->count);
			}
			break;
		case _field_char_block_index:
		case _field_custom_char_block_index:
		case _field_short_block_index:
		case _field_custom_short_block_index:
		case _field_long_block_index:
		case _field_custom_long_block_index:
		{
			tag_block *block = tag_block_index_resolve(tag_index, field, data, parent_element);
			long block_index = tag_field_get_block_index(field, data);

			if (!format_block_element_name(tag_index, block, block_index, buffer, buffer_size))
			{
				csstrnzcpy(buffer, block_index == NONE ? "NONE" : "BAD", buffer_size);
			}

			if (verbose)
			{
				csnzappendf(buffer, buffer_size, "%c%ld", separator, block_index);
			}
			break;
		}
		case _field_data:
			if (verbose && ((tag_data const *)data)->address)
			{
				unsigned long checksum;

				crc_new(&checksum);
				crc_checksum_buffer(&checksum, ((tag_data const *)data)->address, ((tag_data const *)data)->size);
				csnzprintf(buffer, buffer_size, "checksum: %x", checksum);
			}
			else
			{
				csnzprintf(buffer, buffer_size, "%d", ((tag_data const *)data)->size);
			}
			break;
		case _field_vertex_buffer:
		case _field_array_start:
		case _field_array_end:
		case _field_pad:
		case _field_useless_pad:
		case _field_skip:
		case _field_explanation:
		case _field_custom:
			csstrnzcpy(buffer, " ", buffer_size);
			break;
		default:
			match_unreachable(THIS_FILE, 426);
	}

	return buffer;
}

char *field_formatter::format_with_block_reference(tag_block const *parent_block)
{
	if (!data)
	{
		csstrnzcpy(buffer, field->type == _field_explanation ? "" : " ", buffer_size);

		return buffer;
	}

	switch (field->type)
	{
		case _field_char_block_index:
		case _field_custom_char_block_index:
		case _field_short_block_index:
		case _field_custom_short_block_index:
		case _field_long_block_index:
		case _field_custom_long_block_index:
		{
			tag_block *block = tag_block_index_resolve_with_reference(tag_index, field, data, parent_element, (tag_block *)parent_block);
			long block_index = tag_field_get_block_index(field, data);

			if (!format_block_element_name(tag_index, block, block_index, buffer, buffer_size))
			{
				csstrnzcpy(buffer, block_index == NONE ? "NONE" : "BAD", buffer_size);
			}

			if (verbose)
			{
				csnzappendf(buffer, buffer_size, "%c%ld", separator, block_index);
			}
			break;
		}
		default:
			buffer = format();
			break;
	}

	return buffer;
}

char *format_field_name(long tag_index, tag_field const *field, void const *data, void const *parent_element, char *buffer, long buffer_size, bool verbose, char separator)
{
	field_formatter formatter(tag_index, field, data, parent_element, buffer, buffer_size, verbose, separator);

	return formatter.format();
}
