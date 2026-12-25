/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/debug_memory.h"
#include "editor/editor_stubs.h"
#include "guerilla/tag_information.h"
#include "guerilla/tag_utilities.h"
#include "math/real_math.h"
#include "tag_files/files.h"
#include "tag_files/tag_field_scan.h"
#include "tag_files/tag_files.h"
#include "toolbox/tag_helpers.h"
#include "tool/tags_interface.h"

#include <stdlib.h>
#include <string.h>

/* ---------- constants */

/* __FILE__ in the original: sapien's project named this file by its path, guerilla's by its bare name */
#ifdef SAPIEN_BUILD
#define THIS_FILE "\\prophets\\source\\guerilla\\tag_information.cpp"
#else
#define THIS_FILE "tag_information.cpp"
#endif

#define FIELD_DELIMITER '\t'
#define VALUE_DELIMITER ','

#define BEGIN_ELEMENT_STRING_LENGTH 8
#define END_ELEMENT_STRING_LENGTH 12

#define DEGREES_TO_RADIANS 0.017453292f

enum
{
	MAXIMUM_TEXT_NAME_LENGTH = 31,
	MAXIMUM_TEXT_STRING_LENGTH = 255
};

/* ---------- globals */

static char const *field_type_names[NUMBER_OF_TAG_FIELD_TYPES] =
{
	"string",
	"long string",
	"string id",
	"old string id",
	"char integer",
	"short integer",
	"long integer",
	"angle",
	"tag",
	"enum",
	"long flags",
	"word flags",
	"byte flags",
	"point 2d",
	"rectangle 2d",
	"rgb color",
	"argb color",
	"real",
	"real fraction",
	"real point 2d",
	"real point 3d",
	"real vector 2d",
	"real vector 3d",
	"real quaternion",
	"real euler angles 2d",
	"real euler angles 3d",
	"real plane 2d",
	"real plane 3d",
	"real rgb color",
	"real argb color",
	"real hsv color",
	"real ahsv color",
	"short integer bounds",
	"angle bounds",
	"real bounds",
	"fraction bounds",
	"tag reference",
	"block",
	"short block index",
	"short block index",
	"long block index",
	"long block index",
	"data",
	"vertex buffer",
	"array start",
	"array end",
	"pad",
	"useless pad",
	"skip",
	"explanation",
	"custom",
	"struct",
	"terminator X"
};

char const *block_information::begin_element_string = "element ";
char const *block_information::end_element_string = "end element ";

/* ---------- code */

field_information::field_information(block_information *parent_field, tag_field const *field, long offset, long size, void *address, tag_information *tag_info)
{
	this->field = field;
	this->address = address;
	this->tag_info = tag_info;
	this->dialog = NULL;
	this->next_field = NULL;
	this->parent_field = parent_field;
	this->offset = offset;
	this->size = size;
}

field_information::~field_information()
{
}

unsigned long field_information::get_field_render_flags(void *, void *) const
{
	return 0;
}

long field_information::get_indent() const
{
	return 0;
}

short field_information::save_block_states(long *indices, short maximum_count)
{
	if (get_next_field())
	{
		return get_next_field()->save_block_states(indices, maximum_count);
	}

	return 0;
}

short field_information::restore_block_states(long const *indices, short count)
{
	field_information *next = get_next_field();

	if (next)
	{
		return next->restore_block_states(indices, count);
	}

	return 0;
}

void *field_information::fixup_address(void *element_address, field_address_type type) const
{
	match_assert(THIS_FILE, 88, offset!=NONE);

	return element_address ? offset_pointer(element_address, offset) : NULL;
}

void field_information::reset_field(void *field_address)
{
	if (!field_address)
	{
		field_address = address;
	}

	switch (field->type)
	{
	case _field_short_block_index:
	case _field_custom_short_block_index:
	case _field_long_block_index:
	case _field_custom_long_block_index:
		tag_field_set_block_index(field, field_address, NONE, false);
		break;
	case _field_tag_reference:
		tag_reference_set((tag_reference *)field_address, NONE, "");
		break;
	case _field_block:
		break;
	default:
		csmemset(field_address, 0, field_size());
		break;
	}
}

void field_information::reset_address(void *element_address)
{
	address = fixup_address(element_address, _field_address_type_4);
}

void field_information::copy_from_address(void const *source)
{
	copy_field_a_to_b(field, size, source, address);
}

void field_information::copy_to_address(void *destination) const
{
	copy_field_a_to_b(field, size, address, destination);
}

void field_information::copy_field_a_to_b(tag_field const *field, long size, void const *a, void *b)
{
	match_assert(THIS_FILE, 153, size!=NONE);

	switch (field->type)
	{
	case _field_tag_reference:
	{
		tag_reference const *reference = (tag_reference const *)a;

		tag_reference_set((tag_reference *)b, reference->group_tag, reference->name);
		break;
	}
	case _field_block:
	case _field_data:
		break;
	default:
		csmemcpy(b, a, size);
		break;
	}
}

char *field_information::get_visible_name(char *string, short maximum_length)
{
	return unpack_name_field(string, field->name, maximum_length, NONE);
}

char *field_information::get_units(char *string, short maximum_length)
{
	return unpack_name_field(string, field->name, maximum_length, ':');
}

char *field_information::get_help(char *string, short maximum_length)
{
	return unpack_name_field(string, field->name, maximum_length, '#');
}

char *field_information::unpack_name_field(char *string, char const *name, short maximum_length, char separator)
{
	short index = NONE;
	short length = 0;

	if (name)
	{
		if (separator != NONE)
		{
			index = 0;

			while (name[index] != separator && name[index])
			{
				index++;
			}
		}

		if (separator == NONE || name[index])
		{
			index++;

			while (length < maximum_length && name[index] && name[index] != '!' && name[index] != '#' && name[index] != '*' && name[index] != ':' && name[index] != '^' && name[index] != '~')
			{
				string[length] = name[index];
				index++;
				length++;
			}
		}
	}

	string[length] = 0;

	return string;
}

bool field_information::is_read_only() const
{
	return is_read_only(field->name);
}

bool field_information::is_really_read_only() const
{
	return false;
}

bool field_information::is_advanced() const
{
	return field->name && strrchr(field->name, '!');
}

bool field_information::is_block_name() const
{
	return field->name && strrchr(field->name, '^');
}

bool field_information::is_invisible() const
{
	return !tag_field_visible(field) || (field->name && (!strlen(field->name) || (!game_in_editor() && strrchr(field->name, '~'))));
}

void field_information::print(file_reference *file, char *indent, void const *field_address)
{
	if (is_printable())
	{
		char name[33];
		char string[129];

		match_assert(THIS_FILE, 528, field->type>=0 && field->type<NUMBER_OF_TAG_FIELD_TYPES);

		get_visible_name(name, 32);
		to_string(string, 128, VALUE_DELIMITER, field_address, true);
		file_printf(file, "%s%s\t%s\t%s\r\n", indent, name, field_type_names[field->type], string);
	}
}

long field_information::field_size() const
{
	return size;
}

bool field_information::is_printable()
{
	bool printable = false;

	if (field->name && strlen(field->name))
	{
		switch (field->type)
		{
		case _field_array_start:
		case _field_array_end:
		case _field_pad:
		case _field_skip:
		case _field_explanation:
			break;
		default:
			printable = true;
			break;
		}
	}

	return printable;
}

bool field_information::is_read_only(char const *name) const
{
#ifdef SAPIEN_BUILD
	return name && strrchr(name, '*');
#else
	return (name && strrchr(name, '*')) || tag_info->is_read_only();
#endif
}

field_information *field_information::get_next_field_filtered(bool (*filter)(field_information *)) const
{
	field_information *next = next_field;

	if (next && !filter(next))
	{
		return next->get_next_field_filtered(filter);
	}

	return next;
}

field_information *field_information::get_next_printable_field() const
{
	field_information *next = next_field;

	if (next && !next->is_printable())
	{
		next = next->get_next_printable_field();
	}

	return next;
}

tag_block *field_information::get_parent_block() const
{
	return parent_field ? parent_field->get_block() : tag_get_root_block(tag_info->tag_index);
}

block_information::block_information(block_information *parent_field, tag_field const *field, long offset, long size, void *address, tag_information *tag_info) :
	field_information(parent_field, field, offset, size, address, tag_info)
{
	element_index = 0;
	first_child_field = NULL;
	block_name_field = NULL;
}

block_information::~block_information()
{
}

long block_information::get_indent() const
{
	return 0;
}

short block_information::save_block_states(long *indices, short maximum_count)
{
	short result = NONE;

	match_assert(THIS_FILE, 692, indices);

	if (maximum_count > 0)
	{
		short child_count;

		indices[0] = element_index;
		child_count = get_first_child_field()->save_block_states(&indices[1], maximum_count - 1);

		if (child_count != NONE)
		{
			short next_count = get_next_field() ? get_next_field()->save_block_states(&indices[child_count + 1], maximum_count - child_count - 1) : 0;

			if (next_count != NONE)
			{
				result = next_count + child_count + 1;
			}
		}
	}

	return result;
}

short block_information::restore_block_states(long const *indices, short count)
{
	short result;

	match_assert(THIS_FILE, 719, indices);

	result = NONE;

	if (count > 0)
	{
		short child_count;

		if (get_block() && indices[0] >= 0 && indices[0] < get_block()->count)
		{
			set_element(indices[0]);
		}

		child_count = get_first_child_field()->restore_block_states(&indices[1], count - 1);

		if (child_count != NONE)
		{
			field_information *next = get_next_field();
			short next_count = next ? next->restore_block_states(&indices[child_count + 1], count - child_count - 1) : 0;

			if (next_count != NONE)
			{
				result = next_count + child_count + 1;
			}
		}
	}

	return result;
}

void block_information::print_text_header(file_reference *file, char *indent, long element_index)
{
	file_printf(file, "%s%s%d\r\n", indent, begin_element_string, element_index);
}

void block_information::print_text_footer(file_reference *file, char *indent, long element_index)
{
	file_printf(file, "%s%s%d\r\n", indent, end_element_string, element_index);
}

void block_information::print(file_reference *file, char *indent, void const *field_address)
{
	void *old_address = address;
	char child_indent[33];
	long index;

	field_information::print(file, indent, field_address);

	csstrnzcpy(child_indent, indent, sizeof(child_indent));
	csstrnzcat(child_indent, "    ", sizeof(child_indent));

	if (!field_address)
	{
		field_address = address;
	}

	address = (void *)field_address;

	for (index = 0; index < get_block()->count; index++)
	{
		field_information *child_field;

		print_text_header(file, indent, index);

		for (child_field = get_first_child_field(); child_field; child_field = child_field->get_next_field())
		{
			child_field->print(file, child_indent, get_element_field(index, child_field, NULL));
		}

		print_text_footer(file, indent, index);
	}

	address = old_address;
}

void block_information::reset_address(void *element_address)
{
	field_information::reset_address(element_address);

	if (get_block() && get_block()->count > 0)
	{
		set_element(PIN(element_index, 0, ((tag_block *)address)->count - 1));
	}
	else
	{
		set_element(NONE);
	}
}

field_information *block_information::get_first_child_field()
{
	match_assert(THIS_FILE, 1051, field->type==_field_block);

	return first_child_field;
}

field_information *block_information::get_first_child_field_filtered(bool (*filter)(field_information *))
{
	field_information *child_field = get_first_child_field();

	if (!filter(child_field))
	{
		child_field = child_field->get_next_field_filtered(filter);
	}

	return child_field;
}

field_information *block_information::get_first_printable_child_field()
{
	field_information *child_field = get_first_child_field();

	if (!child_field->is_printable())
	{
		child_field = child_field->get_next_printable_field();
	}

	return child_field;
}

void block_information::set_element(long new_index)
{
	void *element;
	field_information *child_field;

	match_assert(THIS_FILE, 1086, field);
	match_assert(THIS_FILE, 1087, field->type==_field_block);
	match_assert(THIS_FILE, 1088, field->definition);
	match_vassert(THIS_FILE, 1089, new_index==NONE || (address && new_index>=0 && new_index<((tag_block *)address)->count), "new_index==NONE || (address && new_index>=0 && new_index<((struct tag_block *)address)->count)");

	child_field = get_first_child_field();
	element = new_index != NONE ? tag_block_get_element((tag_block *)address, new_index) : NULL;

	while (child_field)
	{
		child_field->reset_address(element);
		child_field = child_field->get_next_field();
	}

	element_index = new_index;
}

void *block_information::get_element_field(long index, field_information *child_field, tag_block *block)
{
	tag_field_scan_state state;
	tag_field const *fields;
	void *element;
	void *result;

	if (!block)
	{
		block = get_block();
	}

	match_assert(THIS_FILE, 1142, field);
	match_assert(THIS_FILE, 1143, field->type==_field_block);
	match_assert(THIS_FILE, 1144, field->definition);

	fields = ((tag_block_definition const *)field->definition)->current_field_set->field_ptr;
	result = NULL;
	element = index != NONE && index < block->count ? tag_block_get_element(block, index) : NULL;

	tag_field_scan_state_new(&state, fields, element);
	tag_field_scan_state_add_all_field_types(&state);

	while (tag_field_scan(&state))
	{
		if (child_field->field == state.field)
		{
			result = state.address;
		}
	}

	return result;
}

tag_block *block_information::get_block()
{
	return (tag_block *)address;
}

long block_information::get_element()
{
	return element_index;
}

bool block_information::new_element()
{
	long new_index = tag_block_add_element((tag_block *)address);

	if (new_index != NONE)
	{
		set_element(new_index);
		tags_interface::tag_set_modified(tag_info->tag_index, true);
	}

	return new_index != NONE;
}

bool block_information::insert_element()
{
	long new_index = tag_block_insert_element((tag_block *)address, element_index);

	if (new_index != NONE)
	{
		set_element(new_index);
		tags_interface::tag_set_modified(tag_info->tag_index, true);
	}

	return new_index != NONE;
}

void block_information::delete_element()
{
	tag_info->delete_element(get_block(), element_index);
	set_element(MIN(element_index, get_block()->count - 1));
	tags_interface::tag_set_modified(tag_info->tag_index, true);
}

void block_information::delete_all_elements()
{
	tag_info->delete_all_elements(get_block());
	set_element(NONE);
	tags_interface::tag_set_modified(tag_info->tag_index, true);
}

tag_information::tag_information()
{
	root_field = new tag_field;
	document = NULL;
	fields = NULL;
	root_block = NULL;
	tag_index = NONE;
}

tag_information::~tag_information()
{
	delete root_field;
}

char const *tag_information::get_name() const
{
	return tag_index != NONE ? tag_get_name(tag_index) : "";
}

unsigned long tag_information::get_group_tag() const
{
	return group_tag;
}

tag_group const *tag_information::get_group() const
{
	tag_group const *group = tag_group_get(get_group_tag());

	match_assert(THIS_FILE, 1273, group);

	return group;
}

bool tag_information::is_read_only() const
{
	return tag_file_read_only(tag_get_group_tag(tag_index), tag_get_name(tag_index));
}

bool tag_information::tag_new(unsigned long group_tag, char const *name)
{
	this->group_tag = group_tag;

	if (name)
	{
		tag_index = tags_interface::tag_new(group_tag, name);
	}
	else
	{
		tag_index = NONE;
	}

	if (tag_index != NONE || !name)
	{
		if (create_tag_fields())
		{
			return true;
		}

		tag_close();
	}

	return false;
}

bool tag_information::tag_open(unsigned long group_tag, char const *name)
{
	this->group_tag = group_tag;
	tag_index = tags_interface::tag_open(group_tag, name);

	if (tag_index != NONE)
	{
		if (create_tag_fields())
		{
			return true;
		}

		tag_close();
	}

	return false;
}

bool tag_information::tag_save(char const *name)
{
	if (tag_index != NONE)
	{
		bool success = true;

		if (name && strcmp(name, tag_get_name(tag_index)))
		{
			success = tag_rename(tag_index, name);
		}

		if (success && tags_interface::tag_save(tag_index))
		{
			return true;
		}
	}

	return false;
}

bool tag_information::tag_reset()
{
	delete_tag_fields();

	return create_tag_fields();
}

void tag_information::tag_resync()
{
	root_block->address = tag_get_root_block(tag_index);
	root_block->set_element(0);
}

void tag_information::tag_close()
{
	delete_tag_fields();
	tags_interface::tag_close(tag_index);
	tag_index = NONE;
}

field_information *tag_information::get_first_field()
{
	return fields;
}

field_information *tag_information::get_first_field_filtered(bool (*filter)(field_information *))
{
	field_information *field_info = get_first_field();

	if (!filter(field_info))
	{
		field_info = field_info->get_next_field_filtered(filter);
	}

	return field_info;
}

field_information *tag_information::get_first_printable_field()
{
	field_information *field_info = get_first_field();

	if (!field_info->is_printable())
	{
		field_info = field_info->get_next_printable_field();
	}

	return field_info;
}

int tag_information::filtered_field_count(bool (*filter)(field_information *))
{
	field_information *field_info;
	int count = 0;

	for (field_info = get_first_field(); field_info; field_info = field_info->get_next_field())
	{
		if (filter(field_info))
		{
			count++;
		}
	}

	return count;
}

/* finds the block field with this tag block, among a field and those after it */
block_information *tag_information::find_block_information(field_information *first_field, tag_block *block)
{
	field_information *field_info;
	block_information *result = NULL;

	for (field_info = first_field; field_info; field_info = field_info->get_next_field())
	{
		if (field_info->field->type == _field_block && field_info->address == block)
		{
			result = (block_information *)field_info;
			break;
		}
	}

	return result;
}

block_information *tag_information::tag_block_index_resolve(field_information const *block_index_field_info)
{
	block_information *parent_field;
	tag_block *parent_block;
	tag_block *block;

	match_assert(THIS_FILE, 1618, block_index_field_info);
	match_vassert(THIS_FILE, 1621,
		block_index_field_info->field->type==_field_short_block_index || block_index_field_info->field->type==_field_long_block_index || block_index_field_info->field->type==_field_custom_short_block_index || block_index_field_info->field->type==_field_custom_long_block_index,
		"block_index_field_info->field->type==_field_short_block_index || block_index_field_info->field->type==_field_long_block_index || block_index_field_info->field->type==_field_short_block_index_custom_search || block_index_field_info->field->type==_field_long_block_index_custom_search");
	match_assert(THIS_FILE, 1622, block_index_field_info->address);

	parent_field = block_index_field_info->get_parent_field();
	parent_block = parent_field && parent_field->field && parent_field->field->type == _field_block ? parent_field->get_block() : NULL;
	block = tag_block_index_resolve_with_reference(block_index_field_info->tag_info->tag_index, block_index_field_info->field, block_index_field_info->address, offset_pointer(block_index_field_info->address, -block_index_field_info->parent_element_offset()), parent_block);

	for (parent_field = block_index_field_info->get_parent_field(); parent_field; parent_field = parent_field->get_parent_field())
	{
		block_information *block_info = find_block_information(parent_field->get_first_child_field(), block);

		if (block_info)
		{
			return block_info;
		}
	}

	return find_block_information(block_index_field_info->tag_info->get_first_field(), block);
}

bool tag_information::create_tag_fields()
{
	tag_field *block_fields = get_group()->header_block_definition->current_field_set->field_ptr;
	void *address = tag_index != NONE ? tag_get(NONE, tag_index) : NULL;
	tag_group const *group = tag_group_get(group_tag);

	root_field->name = group->name;
	root_field->definition = group->header_block_definition;
	root_field->type = _field_block;

	match_assert(THIS_FILE, 1714, fields==NULL);

	root_block = new block_information(NULL, root_field, 0, sizeof(tag_block), address ? tag_get_root_block(tag_index) : NULL, this);

	if (create_tag_fields_recursive(NULL, &fields, block_fields, address))
	{
		root_block->first_child_field = fields;
		root_block->set_element(address ? 0 : NONE);

		return true;
	}

	delete_tag_fields();

	return false;
}

void tag_information::destroy_tag_field_information(field_information *first_field)
{
	while (first_field)
	{
		field_information *field_info;

		if (first_field->field->type == _field_block)
		{
			block_information *block_info = (block_information *)first_field;

			if (dynamic_cast<block_information *>(first_field) && block_info->first_child_field)
			{
				destroy_tag_field_information(block_info->first_child_field);
			}
		}

		field_info = first_field;
		first_field = first_field->next_field;
		delete field_info;
	}
}

bool tag_information::set_field_info(tag_field const *new_fields, void *address, bool include_blocks)
{
	field_information *last_field = NULL;
	tag_field_scan_state state;

	match_assert(THIS_FILE, 1893, new_fields);

	delete_tag_fields();

	tag_field_scan_state_new(&state, new_fields, address);
	tag_field_scan_state_add_all_field_types(&state);

	while (tag_field_scan(&state))
	{
		if (include_blocks || state.field->type != _field_block)
		{
			field_information *field_info = new field_information(NULL, state.field, state.offset - state.field_size, state.field_size, state.address, this);

			if (!field_info)
			{
				return false;
			}

			if (last_field)
			{
				last_field->next_field = field_info;
			}
			else
			{
				fields = field_info;
			}

			last_field = field_info;
		}
	}

	return true;
}

bool tag_information::reset_address(void *address)
{
	field_information *field_info = fields;
	tag_field_scan_state state;

	tag_field_scan_state_new(&state, field_info->field, address);
	tag_field_scan_state_add_all_field_types(&state);

	while (tag_field_scan(&state))
	{
		if (field_info->field == state.field)
		{
			field_info->address = state.address;
			field_info = field_info->get_next_field();
		}

		if (!field_info)
		{
			return true;
		}
	}

	match_assert(THIS_FILE, 1960, !field_info);

	return true;
}

void tag_information::delete_element(tag_block *block, long index)
{
	match_assert(THIS_FILE, 1989, index>=0&&index<block->count);
	match_assert(THIS_FILE, 1990, block);

	delete_element_recursive(block, index);
	tag_block_delete_element(block, index);
}

void tag_information::delete_all_elements(tag_block *block)
{
	match_assert(THIS_FILE, 1998, block);

	delete_element_recursive(block, NONE);
	tag_block_delete_all_elements(block);
}

bool tag_information::create_tag_fields_recursive(block_information *parent_field, field_information **first_created_field, tag_field *fields, void *address)
{
	field_information **last_next_field_info = first_created_field;
	tag_field_scan_state state;

	match_assert(THIS_FILE, 2047, first_created_field);
	match_assert(THIS_FILE, 2048, *first_created_field==NULL);
	match_assert(THIS_FILE, 2049, fields);

	tag_field_scan_state_new(&state, fields, address);
	tag_field_scan_state_add_all_field_types(&state);

	while (tag_field_scan(&state))
	{
		field_information *field_info;

		match_assert(THIS_FILE, 2056, last_next_field_info);
		match_assert(THIS_FILE, 2057, *last_next_field_info==NULL);

		field_info = custom_field_info_create(&state, parent_field, &last_next_field_info);

		if (!field_info)
		{
			if (state.field->type == _field_block)
			{
				block_information *block_info = new block_information(parent_field, state.field, state.offset - state.field_size, state.field_size, state.address, this);
				tag_field *block_fields;
				tag_block *block;
				void *element;

				match_assert(THIS_FILE, 2068, block_info->field->definition);

				block = block_info->get_block();
				block_fields = ((tag_block_definition const *)block_info->field->definition)->current_field_set->field_ptr;

				if (block && block->count > 0)
				{
					block_info->element_index = 0;
					element = tag_block_get_element(block, 0);
				}
				else
				{
					element = NULL;
				}

				create_tag_fields_recursive(block_info, &block_info->first_child_field, block_fields, element);
				*last_next_field_info = block_info;
				field_info = block_info;
			}
			else
			{
				field_info = new field_information(parent_field, state.field, state.offset - state.field_size, state.field_size, state.address, this);
				*last_next_field_info = field_info;
			}

			if (!field_info)
			{
				return false;
			}
		}

		if (parent_field && field_info->is_block_name())
		{
			parent_field->block_name_field = field_info;
		}

		last_next_field_info = &field_info->next_field;
	}

	return true;
}
