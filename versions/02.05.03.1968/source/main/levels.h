#ifndef __LEVELS_H__
#define __LEVELS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum e_campaign_id
{
	_campaign_id_none = NONE,
	_campaign_id_default = 1
};

/* The other ids come from the scenarios. */
enum e_map_id
{
	_map_id_use_scenario_path = -2,
	_map_id_none = NONE,
	_map_id_first = 1,
	_map_id_first_coop = 105
};

/* ---------- types */

/* What levels_get_campaign_map_handles and levels_get_multiplayer_map_handles return. */
struct s_level_handle_datum
{
	short identifier;
	bool requires_unlock;
	e_map_id map_id;
};

/* ---------- forward declarations */

struct s_campaign_definition;
struct s_campaign_runtime_level_definition;
struct s_campaign_ui_level_definition;
struct s_multiplayer_ui_level_definition;
struct s_data_array;
struct s_scenario_patch_file;

/* ---------- prototypes */

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

char const *campaign_level_number_to_path(long);
long campaign_level_name_to_level_number(char const *);
long campaign_levels_get_next_level(char const *, bool *);
char const *multiplayer_level_number_to_path(long);
long multiplayer_level_name_to_level_number(char const *);

#endif // __LEVELS_H__
