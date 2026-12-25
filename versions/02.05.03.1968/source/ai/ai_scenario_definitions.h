#ifndef __AI_SCENARIO_DEFINITIONS_H__
#define __AI_SCENARIO_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/tag_groups.h"

/* ---------- types */

struct ai_conversation
{
	char name[32];
	word flags;
	word pad;
	real trigger_dist;
	real run_to_player_dist;
	unsigned long unused[9];
	tag_block participants;
	tag_block lines;
	tag_block unused_block;
};

#endif // __AI_SCENARIO_DEFINITIONS_H__
