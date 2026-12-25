/* ---------- headers */

#include "cseries/cseries.h"
#include "cache/cache_files_windows.h"
#include <xtl.h>

/* ---------- constants */

enum
{
	CACHE_FILE_PAGE_SIZE = 512,

	k_maximum_cached_map_files_count = 20,
	k_maximum_failed_maps_count = 8,
	k_maximum_cache_file_copy_failures = 3,
	k_find_free_map_warning_milliseconds = 30000
};

/* ---------- code */

long cache_file_round_up_read_size(long size)
{
	long rounded_size = size;

	if ((size & (CACHE_FILE_PAGE_SIZE - 1)) != 0)
	{
		rounded_size = (size | (CACHE_FILE_PAGE_SIZE - 1)) + 1;
	}

	return rounded_size;
}
