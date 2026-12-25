/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/bitstream.h"
#include <ctype.h>
#include <stdarg.h>

/* ---------- public code */

#ifdef DEBUG

void c_bitstream::finish_consistency_check()
{
	finish_reading();
}

#endif

void c_bitstream::write_bool_internal(bool value)
{
	write_bit_internal(value);
	handle_value_alignment();
}

bool c_bitstream::read_bool_internal()
{
	bool value = read_bit_internal();

	handle_value_alignment();

	return value;
}

unsigned long c_bitstream::convert_string_to_tag(char const *debug_string)
{
	char const *ptr = debug_string;
	char debug_tag[4];
	long characters_written = 0;

	while (ptr && *ptr)
	{
		if (isalnum(*ptr))
		{
			debug_tag[characters_written] = *ptr;
			characters_written++;

			if (characters_written >= sizeof(debug_tag))
			{
				break;
			}
		}

		ptr++;
	}

	while (characters_written < sizeof(debug_tag))
	{
		debug_tag[characters_written] = '.';
		characters_written++;
	}

	return *(unsigned long *)debug_tag;
}
