/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/joint_behavior.h"
#include "memory/data.h"

/* ---------- prototypes */

bool clump_allow_group_behavior(long clump_index, short behavior_index);

/* ---------- globals */

s_data_array *joint_data;

/* ---------- code */

bool clump_allow_group_behavior(long clump_index, short behavior_index)
{
	return true;
}

void joint_state_iterator_new(joint_state_iterator *iterator)
{
	iterator->iterator.begin(joint_data);
}

void joint_invitation_iterator_new(long actor_index, short behavior_index, joint_invitation_iterator *iterator)
{
	iterator->actor_index = actor_index;
	iterator->behavior_index = behavior_index;
	iterator->invitation_index = NONE;
}
