#ifndef __NETWORK_CLIENT_MANAGER_H__
#define __NETWORK_CLIENT_MANAGER_H__
#pragma once

/* ---------- types */

struct advertised_game_data;
struct message_client_game_update;
struct message_server_game_advertise;
struct message_server_game_settings_update;
struct message_server_game_update;
struct message_server_machine_accepted;
struct network_game_client;
struct network_game_data;
struct network_game_join_parameters;
struct network_machine;
struct network_player;
struct s_transport_secure_nonce;
struct transport_address;

/* ---------- prototypes/NETWORK_CLIENT_MANAGER.CPP */

network_game_client *network_game_client_create(void);
void network_game_client_dispose(network_game_client *client);
void network_game_client_keep_alive(network_game_client *client);
bool network_game_client_idle(network_game_client *client);
unsigned short network_game_client_get_state(network_game_client *client, unsigned short *progress);
bool network_game_client_has_loaded_game(network_game_client *);
bool network_game_client_initiate_join_game(network_game_client *client, advertised_game_data *game, network_game_join_parameters *join_parameters, transport_address *address);
bool network_game_client_leave_game(network_game_client *client);
bool network_game_client_set_machine(network_game_client *client, network_machine *machine);
network_machine *network_game_client_get_machine(network_game_client *client);
short network_game_client_get_machine_index(network_game_client *client);
bool network_game_client_request_remove_player(network_game_client *client, network_player *player);
bool network_game_client_remove_player(network_game_client *client, network_player *player, long quit_out_of_game_time);
advertised_game_data *network_game_client_get_available_games(network_game_client *, short *);
void network_game_client_get_nonce(network_game_client *, s_transport_secure_nonce *);
unsigned short network_game_client_get_error(network_game_client *client);
short network_game_client_get_seconds_to_game_start(network_game_client *client);
bool network_game_client_address_matches_server(network_game_client *client, transport_address *address);
void network_game_client_game_out_of_sync(network_game_client *client);
void network_game_client_send_update_packet(network_game_client *, message_client_game_update const *);
void network_game_client_new_advertised_game(network_game_client *client, message_server_game_advertise *message_packet);
void network_game_client_ponged(network_game_client *client, transport_address *source_address, unsigned long timestamp);
void network_game_client_accepted_into_game(network_game_client *client, transport_address *source_address, message_server_machine_accepted *message_packet);
void network_game_client_rejected_by_game(network_game_client *client, transport_address *source_address, unsigned short rejection_code);
bool network_game_client_game_settings_updated(network_game_client *client, message_server_game_settings_update *message_packet);
long unstrip_player_index(long player_index);
bool network_game_client_game_has_started(network_game_client *client);
void network_game_client_game_shutdown(network_game_client *client);
bool network_game_client_handle_game_update(network_game_client *client, message_server_game_update *message_packet);
bool network_game_client_add_player_to_game(network_game_client *client, network_player *player);
void network_game_client_switch_to_postgame(network_game_client *client);
bool network_game_client_switch_to_pregame(network_game_client *client);
void network_game_client_get_remote_server_address(network_game_client *client, transport_address *address);
network_game_data *network_game_client_get_game(network_game_client *client);
bool network_game_client_server_has_started_game(network_game_client *client);
bool network_game_client_game_completed_initial_startup(network_game_client *);
long network_game_client_get_next_update_number(network_game_client *client);
bool network_client_get_oos(network_game_client *client);
void network_game_client_reset(network_game_client *client, bool teardown_connection);
bool network_game_client_add_player(network_game_client *client, char local_player_index);
bool network_game_client_update_player(network_game_client *, char, network_player *);
bool network_game_client_request_start_time_change(network_game_client *client, short request_type);
void network_game_client_countdown_timer_update(network_game_client *client, short seconds_to_game_start);
bool network_game_client_advertised_game_is_valid(advertised_game_data *advertised_game);
bool network_game_client_advertised_game_is_available(advertised_game_data *);

#endif // __NETWORK_CLIENT_MANAGER_H__
