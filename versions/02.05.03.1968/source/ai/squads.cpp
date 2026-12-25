/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai.h"
#include "ai/squads.h"
#include "memory/data.h"
#include <math.h>
#include <string.h>

/* ---------- types */

struct squad_group_iterator
{
	c_data_iterator<squad_group_datum> iterator;
	long index;
};

/* ---------- prototypes */

void squad_groups_test_activation(void);
void squad_group_test_activation(long squad_group_index);
void squad_groups_update_status(void);
void squad_group_update_status(long squad_group_index);
void hierarchical_set_orders_helper(long squad_group_index, short order_index, bool root);
bool squad_group_valid_orders(squad_group_datum *squad_group);
void squad_group_iterator_new(squad_group_iterator *iterator);
squad_group_datum *squad_group_iterator_next(squad_group_iterator *iterator);

/* ---------- globals */

s_data_array *squad_data;
s_data_array *squad_group_data;

/* ---------- code */

void squads_dispose_from_old_map(void)
{
	data_make_invalid(squad_data);
	data_make_invalid(squad_group_data);
}

void squads_dispose(void)
{
}

void squad_groups_test_activation(void)
{
	squad_group_iterator iterator;
	squad_group_iterator_new(&iterator);
	squad_group_datum *squad_group;
	while ((squad_group = squad_group_iterator_next(&iterator)) != NULL)
	{
		if (squad_group->parent_index == NONE)
		{
			squad_group_test_activation(iterator.index);
		}
	}
}

void squad_groups_update_status(void)
{
	squad_group_iterator iterator;
	squad_group_iterator_new(&iterator);
	squad_group_datum *group;
	while ((group = squad_group_iterator_next(&iterator)) != NULL)
	{
		if (group->parent_index == NONE)
		{
			squad_group_update_status(iterator.index);
		}
	}
}

void hierarchical_set_orders(long squad_group_index, short order_index)
{
	hierarchical_set_orders_helper(squad_group_index, order_index, true);
}

bool squad_group_valid_orders(squad_group_datum *squad_group)
{
	return squad_group->orders_index != NONE;
}

void squad_iterator_new(squad_iterator *iterator)
{
	if (ai_globals->ai_initialized_for_map)
	{
		iterator->iterator.begin(squad_data);
	}
}

void squad_group_iterator_new(squad_group_iterator *iterator)
{
	if (ai_globals->ai_initialized_for_map)
	{
		iterator->iterator.begin(squad_group_data);
	}
}
