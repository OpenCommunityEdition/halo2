/* ---------- headers */

#include "cseries/cseries.h"
#include "hs/object_lists.h"
#include "memory/data.h"
#include "objects/reference_lists.h"

/* ---------- types */

struct object_list_header_datum
{
	short identifier;
	word pad;
	short reference_count;
	short count;
	long first_reference_index;
};

/* ---------- globals */

s_data_array *object_list_header_data;
s_data_array *object_list_data;

/* ---------- public code */

void object_lists_dispose(void)
{
}

void object_lists_initialize_for_new_map(void)
{
	data_make_valid(object_list_header_data);
	data_make_valid(object_list_data);
}

void object_lists_dispose_from_old_map(void)
{
	data_make_invalid(object_list_header_data);
	data_make_invalid(object_list_data);
}

void object_list_delete(long list_index);

long object_list_get_first(long object_list_index, long *reference_index)
{
	long first_object_index = NONE;

	if (object_list_index != NONE)
	{
		object_list_header_datum const *list = DATUM_GET(object_list_header_data, object_list_index, object_list_header_datum const);

		*reference_index = list->first_reference_index;
		first_object_index = object_list_get_next(object_list_index, reference_index);
	}

	return first_object_index;
}

long object_list_get_next(long object_list_index, long *reference_index)
{
	return reference_list_get_next_datum_index(object_list_data, reference_index);
}

void object_list_add_reference(long object_list_index)
{
	if (object_list_index != NONE)
	{
		object_list_header_datum *list = DATUM_GET(object_list_header_data, object_list_index, object_list_header_datum);

		list->reference_count++;
	}
}

void object_list_gc(void)
{
	long object_list_index;

	for (object_list_index = data_next_index(object_list_header_data, NONE);
		object_list_index != NONE;
		object_list_index = data_next_index(object_list_header_data, object_list_index))
	{
		object_list_header_datum const *list = DATUM_GET(object_list_header_data, object_list_index, object_list_header_datum const);

		if (list->reference_count == 0)
		{
			object_list_delete(object_list_index);
		}
	}
}

short object_list_count(long object_list_index)
{
	short count = 0;

	if (object_list_index != NONE)
	{
		object_list_header_datum const *list = DATUM_GET(object_list_header_data, object_list_index, object_list_header_datum const);

		count = list->count;
	}

	return count;
}
