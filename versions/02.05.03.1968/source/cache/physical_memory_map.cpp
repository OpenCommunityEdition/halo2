/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/physical_memory_map.h"
#include <xtl.h>

/* ---------- types */

struct s_physical_memory_journal_entry
{
	memory_stage stage;
	char const *name;
	long size;
	unsigned long flags;
	char const *file;
	long line;
	void *address;
};

/* ---------- code */

s_physical_memory_journal_entry *physical_memory_get_free_journal_entry(void)
{
	s_physical_memory_journal_entry *result = physical_memory_get_journal_entry(NULL);

	return result;
}

s_physical_memory_journal_entry *physical_memory_get_journal_entry(void *ptr);

void physical_memory_free_journal_entry(s_physical_memory_journal_entry *journal_entry)
{
	csmemset(journal_entry, 0, sizeof(s_physical_memory_journal_entry));
}
