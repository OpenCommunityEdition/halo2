#ifndef __NETWORK_LIFE_CYCLE_H__
#define __NETWORK_LIFE_CYCLE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/logic/network_logic.h"
#include "networking/network_game_definitions.h"

/* ---------- forward declarations */

class c_network_session;
class c_network_matchmaking_state;
class c_network_message_gateway;
class c_network_observer;
class c_network_session_manager;
struct _XONLINE_FRIEND;

/* ---------- prototypes */

bool network_life_cycle_create_offline_squad();
bool network_life_cycle_create_system_link_squad();
void network_life_cycle_leave_squad(bool immediate);
bool network_life_cycle_in_live_advertisable_session(c_network_session **session);
bool network_life_cycle_initialize(c_network_message_gateway *, c_network_observer *, c_network_session *, c_network_session *);
void network_life_cycle_dispose();

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct s_player_configuration;
struct s_transport_secure_address;
struct s_transport_secure_identifier;
struct s_transport_secure_key;

bool network_life_cycle_hosting_system_link_session(c_network_session **);
bool network_life_cycle_join_system_link_squad(long, s_transport_secure_identifier const *, s_transport_secure_key const *, s_transport_secure_address const *);
long network_life_cycle_get_squad_state(void);
long network_life_cycle_add_local_user_to_squad(char, s_player_configuration const *);

#endif // __NETWORK_LIFE_CYCLE_H__
