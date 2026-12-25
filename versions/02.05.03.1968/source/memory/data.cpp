/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/data.h"

/* ---------- prototypes */

bool memory_is_set(void *memory, byte value, long length);
void data_unprotect_all(s_data_array const *data);

#ifdef DEBUG

void data_set_protection(s_data_array const *data, long unproteced_element_count); // static, not matched yet

#else

#define data_set_protection(data, unproteced_element_count) ((void)0)

#endif

/* ---------- code */

/* Finds the first bit that is set, from absolute_index on. */
bool memory_is_set(void *memory, byte value, long length) // static, but nothing calls it yet
{
	bool is_equal = true;
	byte *byte_memory = (byte *)memory;
	long index;

	for (index = 0; index < length; index++)
	{
		if (byte_memory[index] != value)
		{
			is_equal = false;
			break;
		}
	}

	return is_equal;
}

void data_unprotect_all(s_data_array const *data) // static, but nothing calls it yet
{
	data_set_protection(data, data->maximum_count);
}
