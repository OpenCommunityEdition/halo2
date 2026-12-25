/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_system_memory.h"
#include "cseries/cseries_windows.h"
#include "cseries/debug_memory.h"
#include "main/main.h"
#include <xtl.h>
#include <xbdm.h>
#include <time.h>

/* ---------- types */

/* Sits right before the memory that system_malloc_aligned returns. */
struct s_aligned_allocation_header
{
	unsigned int size;
	long offset;
};

/* ---------- prototypes */

inline void *system_pointer_from_aligned_pointer(void *aligned_pointer);

/* ---------- public code */

#ifdef DEBUG

void handle_fatal_error(unsigned long exception_code, char const *exception_string)
{
}

#endif

void system_exit(int code)
{
	main_halt_and_catch_fire();
}

bool system_unique_identifiers_equal(system_unique_identifier const *identifier1, system_unique_identifier const *identifier2)
{
	system_unique_identifier zero;

	csmemset(&zero, 0, sizeof(zero));

	return csmemcmp(identifier1, &zero, sizeof(zero)) != 0
		&& csmemcmp(identifier1, identifier2, sizeof(*identifier1)) == 0;
}

unsigned long system_milliseconds(void)
{
	return GetTickCount();
}

unsigned long system_seconds(void)
{
	return time(NULL);
}

void system_get_user_name(char *name, short size)
{
	strncpy_debug(name, "xbox", size);
}

inline void *system_pointer_from_aligned_pointer(void *aligned_pointer)
{
	return pointer_from_address(address_from_pointer(aligned_pointer) - ((s_aligned_allocation_header *)aligned_pointer)[-1].offset);
}

unsigned int system_get_used_memory_size_aligned(void *aligned_pointer)
{
	return system_get_used_memory_size(system_pointer_from_aligned_pointer(aligned_pointer));
}

void system_memory_information_get(s_system_memory_information *information)
{
	MEMORYSTATUS status;

	csmemset(&status, 0, sizeof(status));
	status.dwLength = sizeof(status);
	GlobalMemoryStatus(&status);

	csmemset(information, 0, sizeof(*information));
	information->free = status.dwAvailPhys;
	information->total = status.dwTotalPhys;
	debug_memory_get_tracked_sizes(&information->tracked_heap_size, &information->tracked_nonheap_size);
}

void system_show_wait_cursor(void)
{
}

void system_alert(char const *error_message)
{
}
