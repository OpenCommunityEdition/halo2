/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actors.h"
#include "ai/behavior.h"
#include "ai/behavior_alert.h"

/* ---------- code */

short behavior_alert_get_desire(long actor_index)
{
	short result = _desire_possible;
	return result;
}

short behavior_alert_next(long actor_index, behavior_state *data, behavior_state *new_data)
{
	return k_behavior_return_continue;
}

bool behavior_alert_activate(long actor_index, behavior_state *data)
{
	actor_datum *actor = actor_get(actor_index);
	actor->state.mode = _actor_mode_combat;
	return true;
}
