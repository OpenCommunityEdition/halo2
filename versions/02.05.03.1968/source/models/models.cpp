/* ---------- headers */

#include "cseries/cseries.h"
#include "models/models.h"
#include "tag_files/string_ids.h"

/* ---------- code */

long model_find_node(long model_index, string_id name);
long model_find_node(long model_index, char const *name);

long model_find_node_from_list(long model_index, char const **names)
{
	long node_index = NONE;

	for (long name_index = 0; node_index == NONE && names[name_index] != NULL; name_index++)
	{
		char const *current_name = names[name_index];

		node_index = model_find_node(model_index, current_name);
	}

	return node_index;
}
