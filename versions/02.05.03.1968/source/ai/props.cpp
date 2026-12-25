/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/clump.h"
#include "ai/props.h"
#include "memory/data.h"
#include "saved_games/game_state_allocation.h"

/* ---------- types */

class c_allocation_base;
class c_gamestate_allocation;

/* ---------- globals */

s_data_array *prop_data;
s_data_array *prop_ref_data;
s_data_array *tracking_data;

/* ---------- code */

void props_dispose(void)
{
}

void props_initialize_for_new_map(void)
{
	data_make_valid(prop_data);
	data_make_valid(prop_ref_data);
	data_make_valid(tracking_data);
}

void props_dispose_from_old_map(void)
{
	data_make_invalid(prop_data);
	data_make_invalid(prop_ref_data);
	data_make_invalid(tracking_data);
}

void prop_ref_delete(long actor_index, long clump_index, long prop_ref_index)
{
	prop_ref_datum *pref = PROP_REF_GET(prop_ref_index);
	if (actor_index != NONE)
	{
		actor_remove_prop_ref(pref);
	}
	if (clump_index != NONE)
	{
		clump_remove_prop_ref(pref);
	}
	if (pref->tracking_index != NONE)
	{
		datum_delete(tracking_data, pref->tracking_index);
	}
	datum_delete(prop_ref_data, prop_ref_index);
}

void prop_unacknowledge(long actor_index, long prop_index);

void actor_unacknowledge_orphans(long actor_index)
{
	actor_prop_ref_iterator iterator;
	prop_ref_datum *pref;

	actor_prop_ref_iterator_new(&iterator, actor_index);
	while ((pref = actor_prop_ref_iterator_next(&iterator)) != NULL)
	{
		if (pref->status >= _prop_status_orphan)
		{
			prop_unacknowledge(actor_index, iterator.index);
		}
	}
}
