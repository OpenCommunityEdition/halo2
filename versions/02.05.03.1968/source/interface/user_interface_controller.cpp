/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game.h"
#include "input/controllers.h"
#include "interface/user_interface_controller.h"
#include "interface/user_interface_controller_sign_in.h"
#include "networking/online/online_account_xbox.h"
#include "networking/online/online_bungienet_user.h"
#include "networking/online/online_clan_xbox.h"
#include "networking/online/online_xbox.h"
#include "networking/transport/transport_security.h"
#include "saved_games/player_profile.h"

/* ---------- constants */

enum
{
	k_maximum_queued_events = 4,
	k_maximum_clans_per_user = 8,
	k_maximum_clan_members = 100,
	k_look_sensitivity_min = 1,
	k_look_sensitivity_max = 10,
	k_stick_tab_threshold = 0x7332,
	k_stick_tab_delay_ms = 250,
	k_dpad_tab_delay_ms = 250
};

/* ---------- types */

struct s_user_interface_controller
{
	unsigned long flags;
	long user_index;
	s_player_identifier user_identifier;
	long unknown14;
	s_player_profile player_profile;
	long profile_index;
	long desired_team_index;
	user_interface_controller_handicap handicap;
	e_bungienet_user bungienet_user;
	c_controller_sign_in_setup sign_in_setup;
	bool griefer;
	_XONLINE_USER online_user;
	s_online_clan clan;
	s_clan_member clan_member;
	long clan_enumeration_task_index;
	long clan_member_enumeration_task_index;
	wchar_t display_name[k_maximum_player_profile_name_length];
	s_halo_state_data_wire halo_state_wire;
	unsigned long online_presence_flags;
	bool online_session_id_valid;
	bool online_status_dirty;
	s_transport_secure_identifier online_session_id;
};

struct s_user_interface_controller_globals
{
	s_user_interface_controller controllers[k_number_of_controllers];
	s_event_record queued_events[k_maximum_queued_events];
	bool controller_disconnected[k_number_of_controllers];
	bool suppress_events;
};

/* ---------- globals */

static s_user_interface_controller_globals g_user_interface_controller_globals;

/* ---------- code */

void user_interface_controller_dispose(void)
{
}

void user_interface_controller_event_manager_suppress(bool suppress)
{
	g_user_interface_controller_globals.suppress_events = suppress;
}
