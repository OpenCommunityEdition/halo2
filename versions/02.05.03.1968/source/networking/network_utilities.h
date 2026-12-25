#ifndef __NETWORK_UTILITIES_H__
#define __NETWORK_UTILITIES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"

/* ---------- constants */

enum e_network_executable_type
{
	_network_executable_type_tags = 0,
	_network_executable_type_symbols,
	_network_executable_type_debug,
	_network_executable_type_profile,
	_network_executable_type_release,
	k_network_executable_type_count
};

enum e_bandwidth_usage_type
{
	_bandwidth_usage_type_motion = 0,
	_bandwidth_usage_type_prediction,
	_bandwidth_usage_type_message,
	_bandwidth_usage_type_simulation_event,
	_bandwidth_usage_type_simulation_entity_creation,
	_bandwidth_usage_type_simulation_entity_update,
	_bandwidth_usage_type_breakable_surfaces,
	_bandwidth_usage_type_statborg,
	_bandwidth_usage_type_game_engine,
	_bandwidth_usage_type_player,
	_bandwidth_usage_type_objects,
	_bandwidth_usage_type_unit,
	_bandwidth_usage_type_item,
	_bandwidth_usage_type_generic,
	_bandwidth_usage_type_vehicle,
	_bandwidth_usage_type_projectile,
	_bandwidth_usage_type_weapon,
	_bandwidth_usage_type_turret,
	_bandwidth_usage_type_device,
	k_bandwidth_usage_type_count
};

/* ---------- forward declarations */

class c_bitstream;
struct s_player_appearance;

/* ---------- prototypes */

void network_set_machine_name_ascii(char const *name);
bool network_get_machine_name(wchar_t *name, long name_length);

/* ---------- globals */

extern bool g_bandwidth_profiler;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

bool network_get_random_player_name(unsigned short *name, long name_length);
void network_set_machine_name(unsigned short const *name);

#endif // __NETWORK_UTILITIES_H__
