/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/behavior.h"
#include "ai/behavior_structures.h"
#include "ai/joint_behavior.h"

/* ---------- prototypes */

short behavior_scared_by_leader_select_actors(long actor_index, long jindex, behavior_state *data, ai_information_data *information);

/* ---------- public code */

short behavior_scared_by_leader_select_actors(long actor_index, long jindex, behavior_state *data, ai_information_data *information)
{
	joint_state_datum *jdata = joint_state_get(jindex);
	short actor_count = 0;

	if (invite_actor(actor_index, jdata->scared_by_leader.leader_actor_index, jindex, _desire_important, 1.0f))
	{
		actor_count++;
	}

	return actor_count;
}
