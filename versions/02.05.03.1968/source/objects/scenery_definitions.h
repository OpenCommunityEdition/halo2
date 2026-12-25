#ifndef __SCENERY_DEFINITIONS_H__
#define __SCENERY_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "objects/object_definitions.h"
#include "objects/object_scenario_definitions.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

/* _scenery_definition.flags */
enum
{
	_scenery_physically_simulated_bit = 0
};

enum
{
	_scenario_scenery_pathfinding_default = 0,
	_scenario_scenery_pathfinding_dynamic,
	_scenario_scenery_pathfinding_static
};

/* _scenery_definition.pathfinding_policy */
enum
{
	_scenery_pathfinding_dynamic = 0,
	_scenery_pathfinding_static
};

/* s_scenario_scenery_datum.game_engine_flags: the scenery is only placed in these games. No flag at all means every game. */
enum
{
	_scenario_scenery_ctf_bit = 0,
	_scenario_scenery_slayer_bit,
	_scenario_scenery_oddball_bit,
	_scenario_scenery_king_bit,
	_scenario_scenery_juggernaut_bit,
	_scenario_scenery_territories_bit,
	_scenario_scenery_assault_bit,
	k_scenario_scenery_game_engine_flags_count
};

/* ---------- macros */

#define SCENERY_DEFINITION_TAG 'scen'
#define scenery_definition_get(index) ((struct scenery_definition *)tag_get(SCENERY_DEFINITION_TAG, index))

#define scenery_definition_get(index) ((struct scenery_definition *)tag_get(SCENERY_DEFINITION_TAG, index))

/* ---------- types */

struct _scenery_definition
{
	short pathfinding_policy;
	word flags;
	short lightmapping_policy;
	word pad;
};

struct scenery_definition
{
	_object_definition object;
	_scenery_definition scenery;
};

struct s_scenario_scenery_datum
{
	short unknown_50;
	short pathfinding_object_index;
	long object_index;
	short pathfinding_policy;
	word pad;
};

struct s_scenario_scenery
{
	s_scenario_object_header header;
	s_scenario_object_datum object;
	s_scenario_object_permutation permutation;
	s_scenario_scenery_datum scenery;
};

#endif // __SCENERY_DEFINITIONS_H__
