/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/data.h"
#include "objects/objects.h"
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

/* ---------- constants */

enum
{
	OBJECT_ITERATOR_SIGNATURE = 0x86868686
};

/* ---------- macros */

/* The asserts of this file use it on c_flags. */
#undef TEST_FLAG

/* ---------- prototypes */

long object_name_list_lookup(short name_index); // static, not matched yet

/* ---------- globals */

s_data_array *object_header_data;

/* ---------- code */

void object_iterator_begin(s_object_iterator *iterator, unsigned long type_mask, unsigned char header_mask)
{
	data_verify(object_header_data);

	iterator->signature = OBJECT_ITERATOR_SIGNATURE;
	iterator->type_mask = type_mask ? type_mask : _object_mask_all;
	iterator->header_mask = header_mask;
	iterator->absolute_index = 0;
	iterator->index = NONE;
}

long object_index_from_name_index(short name_index)
{
	return object_name_list_lookup(name_index);
}
