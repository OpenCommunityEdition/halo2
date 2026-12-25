/* ---------- headers */

#include "cseries/cseries.h"
#include "hs/hs.h"
#include "hs/hs_compile.h"
#include "hs/hs_runtime.h"

/* ---------- prototypes */

bool hs_verify_source_offset(long source_offset);
bool hs_parse(long expression_index, short expected_type);

/* ---------- globals */

static struct
{
	bool initialized;
	long compiled_source_size;
	char *compiled_source;
	char *string_constant_buffer;
	long string_constant_buffer_offset;
	long string_constant_buffer_size;
	bool error_since_initialize;
	char const *error_message;
	long error_offset;
	char error_buffer[1024];
	bool malloced;
	bool permanent;
	bool disallow_blocks;
	bool disallow_sets;
	bool variables_predetermined;
	long indent;
} hs_compile_globals;

/* ---------- code */

bool hs_parse_sleep_forever(short function_index, long expression_index)
{
	bool success = false;
	long script_name_index = hs_syntax_get(hs_syntax_get(expression_index)->data)->next_node_index;

	if (script_name_index!=NONE)
	{
		if (hs_parse(script_name_index, _hs_type_script))
		{
			success = true;
		}
	}
	else
	{
		success = true;
	}

	return success;
}

bool hs_verify_source_offset(long source_offset)
{
	bool success = true;

	if (source_offset<0 || source_offset>=hs_compile_globals.compiled_source_size)
	{
		hs_compile_globals.error_message = "bad source offset (you need to recompile.)";
		success = false;
	}

	return success;
}
