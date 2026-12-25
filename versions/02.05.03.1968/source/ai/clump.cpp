/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actors.h"
#include "ai/ai.h"
#include "ai/clump.h"
#include "ai/props.h"
#include "memory/data.h"
#include <stdlib.h>

/* ---------- types */

struct temp_prop
{
	short type;
	long object_index;
	short importance;
	long existing_prop_index;
};

/* ---------- prototypes */

void clump_delete(long clump_index);
int __cdecl clump_qsort_compare_temp_props(void const *p1, void const *p2);
void clump_delete_prop(clump_datum *clump, long prop_index);

/* ---------- globals */

s_data_array *clump_data;

/* ---------- code */

void clumps_create_for_new_map(void)
{
}

void clumps_dispose(void)
{
}

void clumps_dispose_from_old_map(void)
{
	data_make_invalid(clump_data);
}

void clump_delete(long clump_index)
{
	clump_datum *clump = clump_get(clump_index);
	prop_datum *prop;
	clump_prop_iterator prop_iterator;

	clump_prop_iterator_new(&prop_iterator, clump_index);
	while ((prop = clump_prop_iterator_next(&prop_iterator)) != NULL)
	{
		clump_delete_prop(clump, prop_iterator.index);
	}
	{
		clump_actor_iterator iterator;

		clump_actor_iterator_new(&iterator, clump_index);
		while (clump_actor_iterator_next(&iterator) != NULL)
		{
			clump_remove_actor(clump_index, iterator.index);
		}
	}
	datum_delete(clump_data, clump_index);
}

void clump_remove_actor(long clump_index, long actor_index);

int __cdecl clump_qsort_compare_temp_props(void const *p1, void const *p2) // static, but nothing calls it yet
{
	temp_prop const *tp1 = (temp_prop const *)p1;
	temp_prop const *tp2 = (temp_prop const *)p2;

	if (tp1->importance > tp2->importance)
	{
		return -1;
	}
	if (tp1->importance < tp2->importance)
	{
		return 1;
	}
	if (tp1->existing_prop_index != NONE && tp2->existing_prop_index == NONE)
	{
		return -1;
	}
	return 1;
}

void clump_actor_iterator_new(clump_actor_iterator *iterator, long clump_index);
void clump_actor_iterator_new(clump_actor_iterator *iterator, clump_datum *clump);
actor_datum *clump_actor_iterator_next(clump_actor_iterator *iterator);

void clump_prop_iterator_new(clump_prop_iterator *iterator, long clump_index)
{
	clump_datum *clump = clump_get(clump_index);
	iterator->next_index = clump->first_prop_index;
}

prop_datum *clump_prop_iterator_next(clump_prop_iterator *iterator);

void clump_iterator_new(clump_iterator *iterator)
{
	if (ai_globals->ai_initialized_for_map)
	{
		iterator->iterator.begin(clump_data);
	}
}

prop_ref_datum *actor_prop_ref_iterator_next(actor_prop_ref_iterator *iterator)
{
	prop_ref_datum *result = NULL;

	if (iterator->next_index != NONE)
	{
		result = PROP_REF_GET(iterator->next_index);
		iterator->index = iterator->next_index;
		iterator->next_index = result->actor_next_prop_ref_index;
	}
	return result;
}

prop_ref_datum *clump_prop_ref_iterator_next(clump_prop_ref_iterator *iterator)
{
	prop_ref_datum *result = NULL;

	if (iterator->next_index != NONE)
	{
		result = PROP_REF_GET(iterator->next_index);
		iterator->index = iterator->next_index;
		iterator->next_index = result->clump_next_prop_ref_index;
	}
	return result;
}
