/* ---------- headers */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <xtl.h>
#include <xbdm.h>
#include "cseries/cseries.h"
#include "cseries/stack_walk_windows.h"

/* ---------- types */

struct debug_symbol
{
	unsigned long address;
	unsigned long name_string_offset;
	unsigned long library_object_string_offset;
};

struct debug_symbol_table
{
	long number_of_symbols;
	debug_symbol *symbols;
	long string_storage_size;
	char *string_storage;
};

/* The map file numbers the sections by itself: the indices say which section of the executable each of them is, or NONE. */
struct s_stack_walk_globals
{
	bool symbol_table_loaded;
	bool symbol_table_load_notfound;
	bool symbol_table_load_failure;
	char symbol_table_filename[256];
	debug_symbol_table symbol_table;
	bool disregard_symbol_names;
};

/* ---------- globals */

static s_stack_walk_globals stack_walk_globals = { 0 };

/* ---------- public code */

void stack_walk_disregard_symbol_names(bool disregard)
{
	stack_walk_globals.disregard_symbol_names = disregard;
}
