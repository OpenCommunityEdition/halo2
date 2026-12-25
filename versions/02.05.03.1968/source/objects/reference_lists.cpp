/* ---------- headers */

#include "cseries/cseries.h"
#include "objects/reference_lists.h"
#include <xmmintrin.h>

/* ---------- public code */

void reference_list_delete(s_data_array *array, long first_reference_index)
{
	while (first_reference_index != NONE)
	{
		data_reference *reference = (data_reference *)datum_get(array, first_reference_index);
		long next_reference_index = reference->next_reference_index;

		datum_delete(array, first_reference_index);

		first_reference_index = next_reference_index;
	}
}

void reference_list_copy(s_data_array *result, s_data_array const *source)
{
	data_copy(source, result);
}
