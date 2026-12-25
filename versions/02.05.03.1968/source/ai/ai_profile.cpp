/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actors.h"
#include "ai/ai_profile.h"

/* ---------- prototypes */

short ai_meter_swarm_actor(void);

/* ---------- code */

void ai_profile_dispose(void)
{
}

void ai_profile_dispose_from_old_map(void)
{
}

short ai_meter_swarm_actor(void) // static, but nothing calls it yet
{
	actor_iterator iterator;
	actor_datum const *actor;
	short count = 0;

	actor_iterator_new(&iterator, false);

	while ((actor = actor_iterator_next(&iterator)) != NULL)
	{
		count += actor->meta.swarm;
	}

	return count;
}
