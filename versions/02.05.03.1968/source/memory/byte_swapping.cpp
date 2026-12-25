/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/byte_swapping.h"

/* ---------- prototypes */

void _byte_swap_data(byte_swap_definition *definition, void *data, byte_swap_code const *codes, long *total_size_in_bytes, long *total_size_in_codes); // static, not matched yet

/* ---------- public code */

long byte_swap_codes_size(char const *name, byte_swap_code const *codes)
{
	byte_swap_definition definition;
	long size_in_bytes;
	long size_in_codes;

	definition.name = name;
	definition.size = 0;
	definition.codes = codes;
	definition.signature = BYTE_SWAP_DEFINITION_SIGNATURE;

	_byte_swap_data(&definition, NULL, codes, &size_in_bytes, &size_in_codes);

	return size_in_bytes;
}
