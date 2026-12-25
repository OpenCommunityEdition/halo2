#ifndef __GAME_ENGINE_UTIL_H__
#define __GAME_ENGINE_UTIL_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/static_arrays.h"

/* ---------- constants */

enum
{
	k_maximum_teleporters = 16
};

/* scenario_netpoint.type */
enum e_netpoint_type
{
	_netpoint_type_ctf_flag_spawn = 0,
	_netpoint_type_ctf_flag_return,
	_netpoint_type_assault_bomb_spawn,
	_netpoint_type_assault_bomb_return,
	_netpoint_type_oddball_spawn,
	_netpoint_type_teleporter_source = 7,
	_netpoint_type_teleporter_destination,
	_netpoint_type_territories = 10,
	_netpoint_type_hill_first,
	_netpoint_type_hill_last = 18
};

/* scenario_netpoint.team_index */
enum
{
	_netpoint_team_none = NONE,
	_netpoint_team_neutral = 8
};

/* ---------- forward declarations */

enum e_game_variant_type;
enum string_id;
struct game_variant;
class game_engine;
struct s_game_engine_event_data;
struct s_rendered_geometry;
union real_point2d;
union real_point3d;
union real_rgb_color;

/* ---------- types */

class c_netgame_teleporter
{
public:
	bool initialize(long teleporter_index);
	void update_player_teleporter_flags();
	void update();

private:
	bool blocked(long player_index);

	long m_source_netpoint_index;
	long m_destination_netpoint_index;
	long m_recharge_ticks;
	long m_blocked_ticks;
};

/* ---------- prototypes */

#endif // __GAME_ENGINE_UTIL_H__
