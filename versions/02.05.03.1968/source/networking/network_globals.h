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
	bool halt_on_critical_events;
	bool display_bitstream_errors;
	long bitstream_debug_mode;
	bool enable_bitstream_structure_capture;
	bool disable_timeout;
	bool disable_absolute_time;
	bool print_all_traffic;
	bool print_all_messages;
	bool print_replication_requests;
	bool print_packets;
	bool enable_traffic_warnings;
	bool use_experimental_packets;
	bool packet_rate_unlimited;
	long packet_rate_authority;
	long packet_rate_client;
	bool packet_window_unlimited;
	long packet_window_size_bytes;
	bool bandwidth_unlimited;
	long bandwidth_allocation_per_channel;
	bool disable_flood_detection;
	bool disable_stream_control;
	bool skip_countdown;
	bool skip_host_delegation;
	bool ignore_version_checking;
	bool ignore_join_checking;
	bool ignore_migration_checking;
	long maximum_peer_count;
	long maximum_player_count;
	bool dump_random_seeds;
	bool debug_object_logs;
	bool allow_out_of_sync;
	bool distributed_simulation_forced;
	bool distributed_simulation_disabled;
	bool matchmaking_no_gather;
	bool matchmaking_no_search;
	bool matchmaking_observer_enabled;
	bool matchmaking_4_box_testing_enabled;
	bool matchmaking_nat_check_enabled;
	bool matchmaking_fail_arbitration;
	bool connectivity_model_enabled;
	bool prerelease_settings;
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
