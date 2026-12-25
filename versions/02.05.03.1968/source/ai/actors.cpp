/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actors.h"
#include "ai/ai.h"
#include "memory/data.h"

/* ---------- prototypes */

void actor_freeze(long actor_index); // static, not matched yet
void actor_preupdate(long actor_index);
bool actor_general_update(long actor_index); // static, not matched yet
void actor_input_update(long actor_index); // static, not matched yet
bool actor_is_active(actor_datum *actor);

/* ---------- globals */

long global_updating_actor_index = NONE;
s_data_array *actor_data;

/* ---------- code */

void actors_freeze(
	void)
{
	actor_iterator iterator;
	actor_iterator_new(&iterator, true);
	while (actor_iterator_next(&iterator))
	{
		actor_freeze(iterator.index);
	}
}

void actor_preupdate( // static, but nothing calls it yet
	long actor_index)
{
	global_updating_actor_index = actor_index;
	if (actor_general_update(actor_index))
	{
		actor_input_update(actor_index);
	}
}

bool actor_is_active(
	actor_datum *actor)
{
	return actor->meta.active;
}

void actor_iterator_new(
	actor_iterator *iterator,
	bool active_only)
{
	if (ai_globals->ai_initialized_for_map)
	{
		iterator->iterator.begin(actor_data);
		iterator->active_only = active_only;
	}
}

actor_datum *actor_iterator_next(
	actor_iterator *iterator);
