#ifndef __NETWORK_GLOBALS_H__
#define __NETWORK_GLOBALS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

struct s_network_message_test;
struct s_network_simulation_parameters;

/* ---------- types */

struct s_network_globals
{
	bool initialized;
	bool time_locked;
	unsigned long time_locked_timestamp;
	long bitstream_debug_mode;
	bool disable_timeout;
	bool print_all_traffic;
	bool enable_traffic_warnings;
	bool use_experimental_packets;
};

/* ---------- prototypes */

void network_update(void);
void network_receive(void);
void network_send(long);
void network_initialize();
void network_dispose();
void network_simulation_update();
void network_simulation_reset();
void network_simulation_start_latency_spike();
void network_simulation_start_loss_spike();
void network_test_ping();
void network_test_channels_loopback();
void network_test_channels_delete();
bool network_initialized();
void network_test_messages_handle_message(long channel_index, bool test_message_in_sequence, long test_message_identifier);
void network_test_messages_note_test_event(char const *event, s_network_message_test const *message);

/* ---------- globals */

extern s_network_globals network_globals;
extern long g_network_test_matchmaking_playlist_index;
extern bool g_network_status_channels;
extern bool g_network_status_connections;
extern bool g_network_status_leaderboard;
extern unsigned long g_network_status_leaderboard_mask;
extern bool g_network_status_link;
extern bool g_network_status_memory;
extern bool g_network_status_message_queues;
extern bool g_network_status_observer;
extern bool g_network_status_sessions;
extern bool g_network_status_simulation;
extern bool g_network_test;
extern bool g_network_test_channel_accept;
extern bool g_network_test_channel_create_from_ping;
extern bool g_network_test_channel_ignore;
extern bool g_network_test_debug_spheres;
extern bool g_network_test_legacy_update_client_latency;
extern bool g_network_test_legacy_update_server_latency;
extern long g_network_test_rate;
extern bool g_network_test_replication_scheduler;
extern char g_network_status_filter_name[256];
extern s_network_simulation_parameters g_network_simulation_parameters;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

class c_network_channel;
class c_network_connection;
class c_network_link;
class c_network_message_gateway;
class c_network_message_queue;
struct transport_address;

long network_channel_new(char const *name, unsigned long flags);
void network_channel_delete(long channel_index);
c_network_channel *network_channel_get(long channel_index);
long network_connection_new(char const *channel_name);
void network_connection_delete(long connection);
c_network_connection *network_connection_get(long connection_index);
long network_message_queue_new(char const *channel_name);
void network_message_queue_delete(long message_queue_index);
c_network_message_queue *network_message_queue_get(long message_queue_index);
c_network_link *network_link_get(void);
c_network_message_gateway *network_message_gateway_get(void);
void network_status_lines_update(void);
void network_test_handle_ping_reply(transport_address const *);

#endif // __NETWORK_GLOBALS_H__
