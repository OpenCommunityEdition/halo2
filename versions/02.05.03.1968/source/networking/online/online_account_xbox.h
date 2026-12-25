#ifndef __ONLINE_ACCOUNT_XBOX_H__
#define __ONLINE_ACCOUNT_XBOX_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "input/controllers.h"
#include "networking/online/online.h"
#include "networking/online/online_messaging_xbox.h"
#include "networking/online/online_task.h"
#include "networking/online/online_xbox.h"

/* ---------- constants */

enum
{
	k_halo_state_data_magic = 0xFCF1
};

/* s_halo_state_data_wire::flags. What a player does in the menus is a number of two bits. */
enum
{
	_halo_state_data_in_game_bit = 0,
	_halo_state_data_multiplayer_bit,
	_halo_state_data_menu_activity_low_bit,
	_halo_state_data_menu_activity_high_bit
};

enum e_online_notification_type
{
	_online_notification_title_specific_custom = 0,
	_online_notification_friend_invite,
	_online_notification_game_invite,
	_online_notification_clan_recruit,
	_online_notification_tournament_reminder,
	_online_notification_tournament_game_invite,
	_online_notification_system
};

/* ---------- forward declarations */

struct s_transport_secure_identifier;

/* ---------- types */

struct s_online_notification
{
	e_online_notification_type type;
	dword message_id;
	s_message_summary message_summary;
	bool has_text;
	bool has_voice;
	bool from_alternate_title;
	bool has_title_reserved_flags;
};

/* the presence of a player, for the friends lists of all Bungie titles */
struct s_halo_state_data
{
	e_mgs_player_state player_state;
	e_party_state party_state;
	e_game_state game_state;
	short elapsed_time;
	short remaining_time;
};

struct s_halo_state_data_wire
{
	union
	{
		struct
		{
			word magic;
			byte time;
			byte flags;
		};
		struct
		{
			dword : 28;
			dword party_state : 2;
			dword game_state : 2;
		};
	};
};

/* ---------- prototypes */

e_online_notification_type online_notification_retrieve(char);
byte online_gamepad_button_to_passcode_byte(byte button);
bool online_account_requires_passcode(_XONLINE_USER *account);
bool online_search_for_stored_game_invite(_XONLINE_ACCEPTED_GAMEINVITE *stored_invite);
void online_update_player_status(char, unsigned long);
unsigned short online_enumerate_accounts(char controller_index, _XONLINE_USER *const accounts);

/* ---------- globals */

extern long g_logon_task_override_result_code;
extern bool g_override_logon_task;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct _XONLINE_USER;

void online_set_pin_for_user(char, unsigned char *const);
long online_logon_players(_XONLINE_USER *const);
e_online_logon_result online_get_player_logon_results(long);
void online_logout_players(long);
bool online_get_logged_in_player(char controller_index, _XONLINE_USER *online_user);

#endif // __ONLINE_ACCOUNT_XBOX_H__
