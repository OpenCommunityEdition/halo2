#ifndef __ONLINE_CLAN_XBOX_H__
#define __ONLINE_CLAN_XBOX_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "input/controllers.h"
#include "networking/online/online.h"
#include "networking/online/online_xbox.h"

/* ---------- constants */

enum
{
	k_maximum_clan_name_length = 16,
	k_maximum_clan_description_length = 256,
	k_maximum_clan_motto_length = 256,
	k_maximum_clan_url_length = 256,
	k_maximum_clan_data_size = 100,
	k_maximum_clan_member_data_size = 100
};

enum e_game_clan_privilege_level
{
	_game_clan_privilege_level_none = NONE,

	_game_clan_privilege_level_recruit = 0,
	_game_clan_privilege_level_member,
	_game_clan_privilege_level_staff,
	_game_clan_privilege_level_overlord,
	NUMBER_OF_CLAN_PRIVILEGE_LEVELS
};

/* s_clan_member_properties::privileges, XONLINE_TEAM_LIVE_PERMISSIONS */
enum
{
	_clan_privilege_delete_bit = 0,
	_clan_privilege_modify_data_bit,
	_clan_privilege_modify_member_permissions_bit,
	_clan_privilege_delete_member_bit,
	_clan_privilege_recruit_members_bit
};

/* ---------- types */

/* These are Xbox Live's teams: XONLINE_TEAM_PROPERTIES, XONLINE_TEAM, XONLINE_TEAM_MEMBER_PROPERTIES and XONLINE_TEAM_MEMBER. */
#pragma pack(push, 1)
struct s_online_clan_data
{
	wchar_t name[k_maximum_clan_name_length];
	wchar_t description[k_maximum_clan_description_length];
	wchar_t motto[k_maximum_clan_motto_length];
	wchar_t url[k_maximum_clan_url_length];
	word data_size;
	byte data[k_maximum_clan_data_size];
};

struct s_online_clan
{
	s_xuid xuid;
	s_online_clan_data data;
	dword flags;
	s_file_time creation_time;
	dword member_count;
};

struct s_clan_member_properties
{
	union
	{
		dword privileges;                            /* for Xbox Live */
		e_game_clan_privilege_level privilege_level; /* what online_clan_member_get_details makes of them */
	};
	word data_size;
	byte data[k_maximum_clan_member_data_size];
};

struct s_clan_member
{
	s_xuid xuid;
	char gamertag[XONLINE_GAMERTAG_SIZE];
	s_clan_member_properties properties;
	dword flags;
	s_file_time join_time;
};
#pragma pack(pop)

/* ---------- prototypes */

#endif // __ONLINE_CLAN_XBOX_H__
