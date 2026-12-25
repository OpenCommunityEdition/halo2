/* ---------- headers */

#include <stddef.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include "cseries/cseries.h"
#include "cseries/profile.h"
#include "cseries/sort.h"
#include "hs/hs.h"
#include "hs/hs_function.h"
#include "hs/hs_runtime.h"
#include "tag_files/tag_groups.h"

/* ---------- prototypes */

void hs_reset_time(long previous_time);
void hs_tokens_enumerate_add_string(char const *string); // static, not matched yet
void hs_enumerate_from_string_list(char const **strings, short start_index, short count);
void hs_enumerate_block_data(tag_block *block, short element_offset, long size);
void hs_enumerate_special_form_names(void);
void hs_enumerate_function_names(void);
bool alphabetize(long string1_address, long string2_address, void const *compare_data);

/* ---------- globals */

static profile_section hs_update_section = { "hs_update", NONE, true };
static bool recompile;

/* ---------- code */

void hs_reset_time(long previous_time)
{
	hs_runtime_reset_time(previous_time);
}

void hs_recompile(void)
{
	recompile = true;
}

void hs_update(void)
{
	profile_attribute_enter_private(_profile_system_game, _profile_game_subsystem_script);
	profile_enter(hs_update_section);
	hs_runtime_update();
	profile_exit(hs_update_section);
	profile_attribute_exit_private(_profile_system_game, _profile_game_subsystem_script);
}

#ifdef DEBUG

hs_function_definition const *hs_function_get(short function_index);

#endif

short hs_find_function_by_name(char const *name, short num_arguments)
{
	for (long function_index = 0; function_index < hs_function_table_count; function_index++)
	{
		hs_function_definition const *function_definition = hs_function_table[function_index];

		if (!csstricmp(function_definition->name, name) &&
			(TEST_BIT(function_definition->flags, _hs_function_flag_internal) || num_arguments == NONE || hs_function_table[function_index]->formal_parameter_count == num_arguments))
		{
			return (short)function_index;
		}
	}

	return NONE;
}

void hs_enumerate_special_form_names(void) // static, but nothing calls it yet
{
	hs_tokens_enumerate_add_string("script");
	hs_tokens_enumerate_add_string("global");
}

void hs_enumerate_from_string_list(char const **strings, short start_index, short count) // static, but nothing calls it yet
{
	for (short index = start_index; index < count; index++)
	{
		hs_tokens_enumerate_add_string(strings[index]);
	}
}

void hs_enumerate_function_names(void) // static, but nothing calls it yet
{
	for (long function_index = 0; function_index < hs_function_table_count; function_index++)
	{
		hs_tokens_enumerate_add_string(hs_function_get(function_index)->name);
	}
}

void hs_enumerate_block_data(tag_block *block, short element_offset, long size) // static, but nothing calls it yet
{
	for (short block_index = 0; block_index < block->count; block_index++)
	{
		char *element = (char *)tag_block_get_element_with_size(block, block_index, size);

		hs_tokens_enumerate_add_string(element + element_offset);
	}
}

bool alphabetize(long string1_address, long string2_address, void const *compare_data) // static, but nothing calls it yet
{
	char const *string1 = (char const *)string1_address;
	char const *string2 = (char const *)string2_address;
	bool result = csstricmp(string1, string2) > 0;

	return result;
}

void resize_scenario_syntax_data(long count)
{
}
