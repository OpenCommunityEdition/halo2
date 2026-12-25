#ifndef __ACTOR_TYPES_H__
#define __ACTOR_TYPES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum e_actor_type
{
	_actor_elite = 0,
	_actor_jackal,
	_actor_grunt,
	_actor_hunter,
	_actor_engineer,
	_actor_assassin,
	_actor_player,
	_actor_marine,
	_actor_crew,
	_actor_combat_form,
	_actor_infection_form,
	_actor_carrier_form,
	_actor_monitor,
	_actor_sentinel,
	_actor_none,
	_actor_mounted_weapon,
	_actor_brute,
	_actor_prophet,
	_actor_bugger,
	_actor_juggernaut,
	k_actor_type_count
};

/* ---------- types */

struct actor_type_definition
{
	char const *name;
	bool swarm;
	short leader_type;
};

/* ---------- prototypes */

char const *actor_type_get_name(short actor_type);
bool actor_type_get_swarm(short actor_type);

/* ---------- globals */

extern short const g_actor_type_default_team[k_actor_type_count];
extern char const *global_actor_type_names[k_actor_type_count];

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void actor_types_initialize(void);
short actor_type_get_race(short actor_type);

#endif // __ACTOR_TYPES_H__
