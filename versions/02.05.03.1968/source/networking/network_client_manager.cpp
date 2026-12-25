/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/cseries_windows.h"
#include "cache/cache_files_windows.h"
#include "game/game_engine.h"
#include "game/game_time.h"
#include "game/player_queues_new.h"
#include "game/players.h"
#include "input/controllers.h"
#include "interface/user_interface_controller.h"
#include "main/loading.h"
#include "main/main_game.h"
#include "math/random_math.h"
#include "math/real_math.h"
#include "memory/data.h"
#include "networking/bungiexnet/message_header.h"
#include "networking/delivery/network_channel.h"
#include "networking/messages/network_message_gateway.h"
#include "networking/messages/network_messages.h"
#include "networking/network_client_manager.h"
#include "networking/network_client_message_handler.h"
#include "networking/network_game_globals.h"
#include "networking/network_game_manager.h"
#include "networking/network_globals.h"
#include "networking/network_messages.h"
#include "networking/network_server_manager.h"
#include "networking/network_time.h"
#include "networking/network_utilities.h"
#include "networking/transport/transport.h"
#include "networking/transport/transport_address.h"
#include "networking/transport/transport_security.h"
#include "saved_games/player_profile.h"
#include "text/unicode.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\networking\\network_client_manager.cpp"

enum
{
	NETWORK_GAME_CLIENT_SEARCHING_TIMEOUT_MILLISECONDS = 5000,
#ifndef _XBOX
	NETWORK_GAME_CLIENT_GAME_UI_TIMEOUT_MILLISECONDS = 60000,
#endif
	NETWORK_GAME_CLIENT_GAME_TIMEOUT_MILLISECONDS = 15000,
	NETWORK_GAME_CLIENT_GAME_ACKNOWLEDGEMENT_TIMEOUT_MILLISECONDS = 25000,
	NETWORK_GAME_CLIENT_GAME_START_TIMEOUT_MILLISECONDS = 60000,
	NETWORK_GAME_CLIENT_GOING_STALE_MILLISECONDS = 3000,
	NETWORK_GAME_CLIENT_PRECACHE_STATUS_INTERVAL_MILLISECONDS = 1000,
	NETWORK_GAME_CLIENT_INITIAL_STARTUP_UPDATES = 30,
	NETWORK_GAME_CLIENT_LATENCY_TEST_UPDATES = 100
};

enum
{
	_network_game_client_timeout_none = 0,
	_network_game_client_timeout_game,
	_network_game_client_timeout_ingame,
	_network_game_client_timeout_game_start,
	_network_game_client_timeout_searching
};

/* ---------- prototypes */

static bool add_advertised_game(advertised_game_data *available_games, message_server_game_advertise *message_packet);
static void network_game_client_set_error(network_game_client *client, word error);
static bool network_game_client_idle_searching(network_game_client *client);
static bool network_game_client_idle_joining(network_game_client *client);
static bool network_game_client_idle_pregame(network_game_client *client);
static void network_game_client_update_precache_status(network_game_client *client);
static bool network_game_client_idle_ingame(network_game_client *client);
static bool network_game_client_idle_postgame(network_game_client *client);
static bool network_game_client_process_incoming_messages(network_game_client *client);
static bool check_networking_and_generate_error(void);
static bool network_game_client_channel_create(network_game_client *client);
static void network_game_client_channel_delete(network_game_client *client);
static void network_game_client_channel_keep_alive(network_game_client *client);
static bool network_game_client_channel_exists(network_game_client *client);
static bool network_game_client_channel_connected(network_game_client *client);
static bool network_game_client_channel_closed(network_game_client *client);
static bool network_game_client_channel_going_stale(network_game_client *client);
static void network_game_client_channel_get_remote_address(network_game_client *client, transport_address *address);
static bool network_game_client_channel_open(network_game_client *client, transport_address const *address);
static void network_game_client_channel_close(network_game_client *client);
static void network_game_client_channel_send_unreliable(network_game_client *client, message_header *message, transport_address const *address);
static void network_game_client_channel_send_reliable(network_game_client *client, message_header *message);
static bool network_game_client_channel_read(network_game_client *client, message_header *message, word buffer_size, word *message_size, transport_address *source_address);
static bool network_game_client_channel_idle(network_game_client *client, long timeout_type);

/* ---------- globals */

network_game_client network_game_client_dont_use_directly;
bool allow_out_of_sync = false;
bool network_game_client_dont_use_directly_in_use = false;

/* ---------- public code */

network_game_client *network_game_client_create(void)
{
	network_game_client *client = &network_game_client_dont_use_directly;

	match_assert(THIS_FILE, 173, !network_game_client_dont_use_directly_in_use);

	network_game_client_dont_use_directly_in_use = true;
	csmemset(client, 0, sizeof(*client));
	client->channel_index = NONE;

	if (client)
	{
		transport_secure_nonce_generate(&client->nonce);

		if (network_game_client_channel_create(client))
		{
			network_game_client_reset(client, false);
		}
		else
		{
			network_event("network_game_create_client() failed; could not create network connection");
			network_game_client_dispose(client);
			client = NULL;
		}
	}

	return client;
}

void network_game_client_dispose(network_game_client *client)
{
	if (client)
	{
		network_game_client_channel_delete(client);

		match_assert(THIS_FILE, 207, network_game_client_dont_use_directly_in_use);

		network_game_client_dont_use_directly_in_use = false;
	}

	network_event("network client disposed");
}

void network_game_client_keep_alive(network_game_client *client)
{
	network_game_client_channel_keep_alive(client);
}

bool network_game_client_idle(network_game_client *client)
{
	bool success = false;

	match_assert(THIS_FILE, 227, client);

	switch (client->state)
	{
	case _network_game_client_state_searching:
		success = network_game_client_idle_searching(client);

		if (!success)
		{
			network_event("network_game_client_idle_searching() failed");
		}

		break;

	case _network_game_client_state_joining:
		success = network_game_client_idle_joining(client);

		if (!success)
		{
			network_event("network_game_client_idle_joining() failed");
		}

		break;

	case _network_game_client_state_pregame:
		success = network_game_client_idle_pregame(client);

		if (!success)
		{
			network_event("network_game_client_idle_pregame() failed");
		}

		break;

	case _network_game_client_state_ingame:
		success = network_game_client_idle_ingame(client);

		if (!success)
		{
			network_event("network_game_client_idle_ingame() failed");
		}

		break;

	case _network_game_client_state_postgame:
		success = network_game_client_idle_postgame(client);

		if (!success)
		{
			network_event("network_game_client_idle_postgame() failed");
		}

		break;

	default:
		match_assert(THIS_FILE, 267, !"unknown client state");
		break;
	}

	return success;
}

word network_game_client_get_state(network_game_client *client, word *progress)
{
	match_assert(THIS_FILE, 278, client);

	if (progress)
	{
		*progress = 0;
	}

	return client->state;
}

bool network_game_client_has_loaded_game(network_game_client *client)
{
	match_assert(THIS_FILE, 291, client);

	return client->game_loaded;
}

bool network_game_client_initiate_join_game(network_game_client *client, advertised_game_data *game, network_game_join_parameters *join_parameters, transport_address *address)
{
	bool success = true;

	match_assert(THIS_FILE, 375, client && (client->state == _network_game_client_state_searching) && game && join_parameters && network_game_client_channel_exists(client) && !network_game_client_channel_connected(client));

	client->last_sent_update_number = NONE;
	csmemcpy(&client->join_parameters, join_parameters, sizeof(client->join_parameters));

	if (network_game_client_channel_open(client, address))
	{
		client->state = _network_game_client_state_joining;
		network_event("attempting to connect to game @ %s", transport_address_get_string(address));
	}
	else
	{
		network_event("failed attempt to initiate a connection to game @ %s", transport_address_get_string(address));
		success = false;
	}

	return success;
}

bool network_game_client_leave_game(network_game_client *client)
{
	bool success = true;

	match_assert(THIS_FILE, 408, client && network_game_client_channel_exists(client));

	network_event("leaving network game");

	switch (client->state)
	{
	case _network_game_client_state_searching:
		match_assert(THIS_FILE, 415, !network_game_client_channel_connected(client));
		break;

	case _network_game_client_state_joining:
		break;

	case _network_game_client_state_pregame:
		if (network_game_client_channel_connected(client))
		{
			message_client_graceful_game_exit_pregame exit_message;
			message_header *message;

			exit_message.unused = 0;
			message = create_network_game_message(_message_type_client_graceful_game_exit_pregame, &exit_message, sizeof(exit_message));

			if (message)
			{
				network_game_client_channel_send_reliable(client, message);
			}
			else
			{
				network_event("failed to create a message_client_graceful_game_exit_pregame message");
			}
		}

		break;

	case _network_game_client_state_ingame:
		break;

	case _network_game_client_state_postgame:
		if (network_game_client_channel_connected(client))
		{
			message_client_graceful_game_exit_postgame exit_message;
			message_header *message;

			exit_message.unused = 0;
			message = create_network_game_message(_message_type_client_graceful_game_exit_postgame, &exit_message, sizeof(exit_message));

			if (message)
			{
				network_game_client_channel_send_reliable(client, message);
			}
		}

		break;

	default:
		network_event("client is in an unknown state");
		break;
	}

	network_game_client_channel_close(client);
	network_game_invalidate(&client->game);
	client->game_loaded = false;
	client->state = _network_game_client_state_searching;

	return success;
}

bool network_game_client_set_machine(network_game_client *client, network_machine *machine)
{
	match_assert(THIS_FILE, 477, client && (client->machine_index<MAXIMUM_NETWORK_MACHINE_COUNT) && network_machine_is_valid(machine));

	csmemcpy(&client->game.machines[client->machine_index], machine, sizeof(*machine));

	return true;
}

network_machine *network_game_client_get_machine(network_game_client *client)
{
	network_machine *machine = NULL;

	if (client && client->machine_index >= 0 && client->machine_index < MAXIMUM_NETWORK_MACHINE_COUNT)
	{
		machine = &client->game.machines[client->machine_index];
	}
	else
	{
		machine = NULL;
	}

	return machine;
}

short network_game_client_get_machine_index(network_game_client *client)
{
	match_assert(THIS_FILE, 505, client);

	return client->machine_index;
}

bool network_game_client_request_remove_player(network_game_client *client, network_player *player)
{
	bool success = true;

	match_assert(THIS_FILE, 516, client && network_player_is_valid(player));
	match_vassert(THIS_FILE, 517, client->game.machines[client->machine_index].machine_index == player->machine_index, "client's can only remove players from their own machines");

	network_event("requesting a player removal (controller index #%d)", player->machine_controller_index);

	switch (client->state)
	{
	case _network_game_client_state_searching:
	case _network_game_client_state_joining:
		network_event("can't remove players from a game until after a game is joined");
		success = false;
		break;

	case _network_game_client_state_pregame:
	{
		message_client_remove_player_request_pregame request;
		message_header *message;

		csmemcpy(&request.player, player, sizeof(request.player));
		message = create_network_game_message(_message_type_client_remove_player_request_pregame, &request, sizeof(request));

		if (message)
		{
			network_game_client_channel_send_reliable(client, message);
			success = true;
		}
		else
		{
			network_event("failed to create a message_client_remove_player_request_pregame mesage");
			success = false;
		}

		break;
	}

	case _network_game_client_state_ingame:
	{
		message_client_remove_player_request_ingame request;
		message_header *message;

		csmemcpy(&request.player, player, sizeof(request.player));
		message = create_network_game_message(_message_type_client_remove_player_request_ingame, &request, sizeof(request));

		if (message)
		{
			network_game_client_channel_send_reliable(client, message);
			success = true;
		}
		else
		{
			network_event("failed to create a message_client_remove_player_request_ingame message");
			success = false;
		}

		break;
	}

	case _network_game_client_state_postgame:
	{
		message_client_remove_player_request_postgame request;
		message_header *message;

		csmemcpy(&request.player, player, sizeof(request.player));
		message = create_network_game_message(_message_type_client_remove_player_request_postgame, &request, sizeof(request));

		if (message)
		{
			network_game_client_channel_send_reliable(client, message);
		}
		else
		{
			network_event("failed to create a message_client_remove_player_request_postgame message");
			success = false;
		}

		break;
	}

	default:
		network_event("client is in an unknown state");
		break;
	}

	return success;
}

bool network_game_client_remove_player(network_game_client *client, network_player *player, long quit_out_of_game_time)
{
	long network_player_index;
	bool success = false;
	long player_index = NONE;

	match_assert(THIS_FILE, 604, client && player);

	for (network_player_index = 0; network_player_index < NETWORK_GAME_MAXIMUM_PLAYER_COUNT; network_player_index++)
	{
		if (network_player_is_valid(&client->game.players[network_player_index]) &&
			client->game.players[network_player_index].machine_index == player->machine_index &&
			client->game.players[network_player_index].machine_controller_index == player->machine_controller_index)
		{
			player_index = unstrip_player_index(client->game.players[network_player_index].player_list_index);
			success = network_game_remove_player(&client->game, player);
			break;
		}
	}

	if (success && network_game_client_has_loaded_game(client))
	{
		if (player_index && player_index != NONE)
		{
			player_datum *datum = player_get(player_index);

			if (quit_out_of_game_time != NONE)
			{
				error(_error_silent, "%x quit of of game at tick %d (now %d)", player_index, quit_out_of_game_time, game_time_get());
				datum->quit_out_of_game_time = quit_out_of_game_time;
			}

			for (network_player_index = 0; network_player_index < NETWORK_GAME_MAXIMUM_PLAYER_COUNT; network_player_index++)
			{
				if (network_player_is_valid(&client->game.players[network_player_index]) &&
					client->game.players[network_player_index].machine_index == client->machine_index)
				{
					break;
				}
			}

			if (network_player_index == NETWORK_GAME_MAXIMUM_PLAYER_COUNT)
			{
				network_event("no local users remain in the game, exiting the game now");
				network_game_abort();
			}
		}
		else
		{
			error(_error_silent, "network game tried to delete a player with a phony player index (#0x%08lX)", player_index);
			success = false;
		}
	}

	return success;
}

advertised_game_data *network_game_client_get_available_games(network_game_client *client, short *count)
{
	match_assert(THIS_FILE, 661, client);
	match_assert(THIS_FILE, 662, count);

	*count = MAXIMUM_NETWORK_ADVERTISED_GAMES;

	return client->available_games;
}

void network_game_client_get_nonce(network_game_client *client, s_transport_secure_nonce *nonce)
{
	match_assert(THIS_FILE, 673, client);
	match_assert(THIS_FILE, 674, nonce);

	*nonce = client->nonce;
}

word network_game_client_get_error(network_game_client *client)
{
	match_assert(THIS_FILE, 684, client);

	return client->error;
}

short network_game_client_get_seconds_to_game_start(network_game_client *client)
{
	match_assert(THIS_FILE, 692, client);

	return client->seconds_to_game_start;
}

bool network_game_client_address_matches_server(network_game_client *client, transport_address *address)
{
	transport_address server_address;

	match_assert(THIS_FILE, 703, address != NULL);
	match_assert(THIS_FILE, 704, transport_address_valid(address));

	network_game_client_get_remote_server_address(client, &server_address);

	return transport_address_equivalent(address, &server_address, false);
}

void network_game_client_game_out_of_sync(network_game_client *client)
{
	if (!allow_out_of_sync)
	{
		network_event("local machine is out of sync with the server");
#ifdef _XBOX
		random_seed_debug_out_of_sync();
#endif

		if (!client->out_of_sync)
		{
			char controller_index;

			for (controller_index = players_first_active_controller();
				controller_index != k_no_controller;
				controller_index = players_next_active_controller(controller_index))
			{
			}
		}

		client->out_of_sync = true;
	}
}

void network_game_client_send_update_packet(network_game_client *client, message_client_game_update const *message_packet)
{
	message_header *message;

	match_assert(THIS_FILE, 746, client);

	message = create_network_game_message(_message_type_client_game_update, (void *)message_packet, sizeof(*message_packet));

	if (message)
	{
		network_game_client_channel_send_reliable(client, message);
		client->last_sent_update_number = message_packet->bits & CLIENT_UPDATE_NUMBER_MASK;
	}
	else
	{
		network_event("failed to create a _message_type_client_game_update message");
	}
}

void network_game_client_new_advertised_game(network_game_client *client, message_server_game_advertise *message_packet)
{
	bool success;

	match_assert(THIS_FILE, 774, client && message_packet);

	success = add_advertised_game(client->available_games, message_packet);
}

void network_game_client_ponged(network_game_client *client, transport_address *source_address, unsigned long timestamp)
{
	match_assert(THIS_FILE, 785, client && source_address);

	if (client->pinging && transport_address_equivalent(source_address, &client->ping_address, false))
	{
		unsigned long current_time = system_milliseconds();

		if (timestamp <= current_time)
		{
			client->average_ping = (client->average_ping * client->ping_count + (current_time - timestamp)) / (client->ping_count + 1);
			client->ping_count = client->ping_count + 1;
		}
		else
		{
			network_event("received a pong from the future");
		}
	}
	else
	{
		network_event("received a pong from a system we aren't interested in");
	}
}

void network_game_client_accepted_into_game(network_game_client *client, transport_address *source_address, message_server_machine_accepted *message_packet)
{
	match_assert(THIS_FILE, 817, client && source_address && message_packet && (client->state == _network_game_client_state_joining));

	if (message_packet->machine_index >= 0 && message_packet->machine_index < MAXIMUM_NETWORK_MACHINE_COUNT)
	{
		message_client_settings_request settings_message;
		message_header *message;

		client->machine_index = message_packet->machine_index;
		client->game.machines[message_packet->machine_index].machine_index = (char)message_packet->machine_index;
		client->state = _network_game_client_state_pregame;
		network_game_set_random_seed(message_packet->server_random_seed);
		network_event("successfully joined a net game; our machine is #%d", message_packet->machine_index);

		network_get_machine_name(settings_message.machine.name, MAXIMUM_NETWORK_GAME_MACHINE_NAME_LENGTH);
		settings_message.machine.machine_index = (char)message_packet->machine_index;
		message = create_network_game_message(_message_type_client_settings_request, &settings_message, sizeof(settings_message));

		if (message)
		{
			network_game_client_channel_send_reliable(client, message);
		}
		else
		{
			network_event("failed to create a message_client_settings_request message");
		}
	}
	else
	{
		network_event("received a message_server_machine_accepted message with a bad machine_index");
	}
}

void network_game_client_rejected_by_game(network_game_client *client, transport_address *source_address, word rejection_code)
{
	char *rejection_string = "<unknown>";

	match_assert(THIS_FILE, 862, client && source_address);

	client->state = _network_game_client_state_searching;

	switch (rejection_code)
	{
	case _rejection_code_version_too_old:
		rejection_string = "_rejection_code_version_too_old";
		break;

	case _rejection_code_version_too_new:
		rejection_string = "_rejection_code_version_too_new";
		break;

	case _rejection_code_bad_join_token:
		rejection_string = "_rejection_code_bad_join_token";
		break;

	case _rejection_code_bad_password:
		rejection_string = "_rejection_code_bad_password";
		break;

	case _rejection_code_game_is_full:
		rejection_string = "_rejection_code_game_is_full";
		break;

	case _rejection_code_game_is_closed:
		rejection_string = "_rejection_code_game_is_closed";
		break;

	case _rejection_code_blacklisted_machine:
		rejection_string = "_rejection_code_blacklisted_machine";
		break;
	}

	network_event("unable to join game: reason= #%d/%s", rejection_code, rejection_string);
	network_game_client_reset(client, true);
}

bool network_game_client_game_settings_updated(network_game_client *client, message_server_game_settings_update *message_packet)
{
	bool success;

	match_assert(THIS_FILE, 889, client && message_packet);

	if (message_packet->game.machine_count >= 0 && message_packet->game.machine_count <= MAXIMUM_NETWORK_MACHINE_COUNT &&
		message_packet->game.player_count >= 0 && message_packet->game.player_count <= NETWORK_GAME_MAXIMUM_PLAYER_COUNT)
	{
		if (strcmp(message_packet->game.map_name, client->game.map_name))
		{
			network_event("precaching map '%s'...", message_packet->game.map_name);
			main_load_map(message_packet->game.map_name, _level_loading_blocking);
		}

		csmemcpy(&client->game, &message_packet->game, sizeof(client->game));

		network_event(
			"received updated game settings from the server; there are %d players on %d machines in the game",
			message_packet->game.player_count,
			message_packet->game.machine_count);
		network_event("player count %d machine count %d", message_packet->game.player_count, message_packet->game.machine_count);
		success = true;
	}
	else
	{
		network_event(
			"invalid message_server_game_settings_update message received player count %d machine count %d",
			message_packet->game.player_count,
			message_packet->game.machine_count);
		success = false;
	}

	return success;
}

long unstrip_player_index(long player_index)
{
	c_data_iterator<player_datum> iterator;
	long result = NONE;

	iterator.begin(player_data);

	while (iterator.next())
	{
		if (DATUM_INDEX_TO_ABSOLUTE_INDEX(iterator.get_index()) == DATUM_INDEX_TO_ABSOLUTE_INDEX(player_index))
		{
			result = iterator.get_index();
			break;
		}
	}

	return result;
}

bool network_game_client_game_has_started(network_game_client *client)
{
	match_assert(THIS_FILE, 942, client);
	match_assert(THIS_FILE, 943, client->state == _network_game_client_state_pregame);
	match_assert(THIS_FILE, 944, !client->game_loaded);

	client->seconds_to_game_start = NONE;

	network_time_lock(false);
	network_game_client_keep_alive(client);
	client->game_loaded = network_game_create_game_objects(&client->game, client->machine_index);
	network_time_lock(true);
	network_game_client_keep_alive(client);

	if (client->game_loaded)
	{
		message_client_loaded loaded_message;
		message_header *message;

		loaded_message.unused = 0;
		message = create_network_game_message(_message_type_client_loaded, &loaded_message, sizeof(loaded_message));

		if (message)
		{
			network_game_client_channel_send_reliable(client, message);
			network_event("local machine is loaded & ready to play");
			client->state = _network_game_client_state_ingame;
			client->last_sent_update_number = 0;
			client->next_update_number = 0;
			client->last_update_time = 0;
			client->connection_going_stale = false;
		}
		else
		{
			network_event("failed to create a message_client_loaded message");
		}
	}
	else
	{
		network_event("failed to load the necessary game data");
		error(_error_silent, "network_game_client_game_has_started: unable to load the game, damaged media?!");
	}

	return client->state == _network_game_client_state_ingame;
}

void network_game_client_game_shutdown(network_game_client *client)
{
	match_assert(THIS_FILE, 999, client);

	network_game_client_set_error(client, _network_game_client_error_host_closed_down);
	network_event("the game host is shutting down");
	network_game_abort();
}

bool network_game_client_handle_game_update(network_game_client *client, message_server_game_update *message_packet)
{
	game_update update;
	bool success = false;

	match_assert(THIS_FILE, 1015, client && message_packet);

	if (message_packet->player_count < client->game.player_count)
	{
		csmemset(
			&message_packet->action_update[message_packet->player_count],
			0,
			(client->game.player_count - message_packet->player_count) * sizeof(player_action));
		message_packet->player_count = client->game.player_count;
	}

	if (message_packet->update_number != client->next_update_number)
	{
		network_event("out of sync: missed a server update (expected #%ld, got #%ld)", client->next_update_number, message_packet->update_number);
		network_game_client_game_out_of_sync(client);
	}
	else if (!global_network_game_server_get())
	{
		if (game_time_get() == message_packet->update_number && message_packet->debug_game_time != game_time_get())
		{
			network_event("not a bug, but update %d time %d our time %d", message_packet->update_number, message_packet->debug_game_time, game_time_get());
		}

		if (game_time_get() == message_packet->debug_game_time && message_packet->debug_random_seed != get_random_seed())
		{
			network_event(
				"out of sync: client/server random seed mismatch, update= #%ld, game time= #%ld (%ld) (#%lx/#%lx)",
				message_packet->update_number,
				game_time_get(),
				message_packet->debug_game_time,
				get_random_seed(),
				message_packet->debug_random_seed);
			network_game_client_game_out_of_sync(client);
		}

		if (!(message_packet->update_number % TICKS_PER_SECOND))
		{
			network_event(
				"client gametime latency is %d, update latency is %d",
				message_packet->update_number - game_time_get(),
				client->last_sent_update_number - message_packet->client_update_numbers[client->machine_index]);
		}
	}

	update.number_of_actions = message_packet->player_count;
	csmemcpy(update.actions, message_packet->action_update, update.number_of_actions * sizeof(*update.actions));
	update_client_handle_server_update(&update, message_packet->update_number);
	client->next_update_number++;
	client->last_update_time = system_milliseconds();
	success = true;

	return success;
}

bool network_game_client_add_player_to_game(network_game_client *client, network_player *player)
{
	bool success = false;

	match_assert(THIS_FILE, 1087, client && player);

	if (network_player_is_valid(player) && network_game_find_player(&client->game, player) == NONE)
	{
		success = network_game_add_player(&client->game, player);

		if (success && client->state == _network_game_client_state_ingame)
		{
			long player_index;

			player = &client->game.players[client->game.player_count - 1];
			network_game_spawn_player(player);
			player_index = unstrip_player_index(player->player_list_index);
			update_client_add_player(player_index);

			if (global_network_game_server_get())
			{
				update_server_add_player(player_index);
			}
		}
	}

	if (success)
	{
		network_event("added new player to the game (machine #%d / controller #%d)", player->machine_index, player->machine_controller_index);
	}

	return success;
}

void network_game_client_switch_to_postgame(network_game_client *client)
{
	match_assert(THIS_FILE, 1131, client);

	game_engine_switch_to_postgame();
	client->state = _network_game_client_state_postgame;
	network_event("switching to postgame");
}

bool network_game_client_switch_to_pregame(network_game_client *client)
{
	match_assert(THIS_FILE, 1144, client);

	if (client->state != _network_game_client_state_pregame)
	{
		network_event("switching to pregame");
		client->last_sent_update_number = 0;
		client->next_update_number = 0;
		client->last_update_time = 0;
		client->connection_going_stale = false;
		client->state = _network_game_client_state_pregame;
		client->out_of_sync = false;
		client->game_loaded = false;
		game_time_set_paused(true);
		main_menu_launch_pregame();
	}

	return true;
}

void network_game_client_get_remote_server_address(network_game_client *client, transport_address *address)
{
	network_game_client_channel_get_remote_address(client, address);
}

network_game_data *network_game_client_get_game(network_game_client *client)
{
	match_assert(THIS_FILE, 1181, client);

	return &client->game;
}

bool network_game_client_server_has_started_game(network_game_client *client)
{
	match_assert(THIS_FILE, 1189, client);

	return client->next_update_number > 0;
}

bool network_game_client_game_completed_initial_startup(network_game_client *client)
{
	match_assert(THIS_FILE, 1197, client);

	return client->next_update_number > NETWORK_GAME_CLIENT_INITIAL_STARTUP_UPDATES;
}

long network_game_client_get_next_update_number(network_game_client *client)
{
	match_assert(THIS_FILE, 1205, client);

	return client->next_update_number;
}

bool network_client_get_oos(network_game_client *client)
{
	match_assert(THIS_FILE, 1213, client);

	return client->out_of_sync;
}

void network_game_client_reset(network_game_client *client, bool teardown_connection)
{
	match_assert(THIS_FILE, 1222, client);

	network_game_invalidate(&client->game);
	client->game_loaded = false;
	client->machine_index = NONE;
	client->state = _network_game_client_state_searching;

	if (teardown_connection && network_game_client_channel_connected(client))
	{
		network_game_client_channel_close(client);
		client->flags &= ~FLAG(_network_game_client_connected_to_server_bit);
	}

	client->error = _network_game_client_error_none;
	client->flags &= ~FLAG(_network_game_client_sent_join_request_to_server_bit);
	client->last_broadcast_search_time = 0;
	client->last_sent_update_number = 0;
	client->next_update_number = 0;
	client->last_update_time = 0;
	client->connection_going_stale = false;
	client->seconds_to_game_start = NONE;
	client->out_of_sync = false;
}

bool network_game_client_add_player(network_game_client *client, char controller_index)
{
	player_profile profile;
	network_player player;
	bool success = true;

	match_assert(THIS_FILE, 1256, client);
	match_assert(THIS_FILE, 1257, controller_index>=0 && controller_index<k_number_of_controllers);

	user_interface_controller_get_player_profile(controller_index, &profile);
	player.machine_index = (char)client->machine_index;
	player.machine_controller_index = controller_index;
	ustrnzcpy(player.name, profile.player_name, MAXIMUM_NETWORK_GAME_PLAYER_NAME_LENGTH);
	player.primary_color_index = (char)profile.primary_color_index;
	player.team_index = NONE;
	player.player_list_index = NONE;
	network_event("requesting a player addition (controller index #%d)", player.machine_controller_index);

	switch (client->state)
	{
	case _network_game_client_state_searching:
	case _network_game_client_state_joining:
		network_event("can't add players to a game until after a game is joined");
		success = false;
		break;

	case _network_game_client_state_pregame:
	{
		message_client_add_player_request_pregame request;
		message_header *message;

		csmemcpy(&request.player, &player, sizeof(request.player));
		message = create_network_game_message(_message_type_client_add_player_request_pregame, &request, sizeof(request));

		if (message)
		{
			network_game_client_channel_send_reliable(client, message);
		}
		else
		{
			network_event("failed to create a message_client_add_player_request_pregame message");
		}

		break;
	}

	case _network_game_client_state_ingame:
	{
		message_client_add_player_request_ingame request;
		message_header *message;

		csmemcpy(&request.player, &player, sizeof(request.player));
		message = create_network_game_message(_message_type_client_add_player_request_ingame, &request, sizeof(request));

		if (message)
		{
			network_game_client_channel_send_reliable(client, message);
		}
		else
		{
			network_event("failed to create a message_client_add_player_request_ingame message");
		}

		break;
	}

	case _network_game_client_state_postgame:
		network_event("client tried to add a new player in post-game");
		success = false;
		break;

	default:
		network_event("client is in an unknown state");
		break;
	}

	return success;
}

bool network_game_client_update_player(network_game_client *client, char controller_index, network_player *player)
{
	message_client_player_settings_request request;
	message_header *message;
	bool success = false;

	match_assert(THIS_FILE, 1337, client && player);
	match_assert(THIS_FILE, 1338, player->machine_index==client->machine_index);
	match_assert(THIS_FILE, 1339, player->machine_controller_index==controller_index);
	match_assert(THIS_FILE, 1340, network_player_is_valid(player));

	csmemcpy(&request.player, player, sizeof(request.player));

	if (request.player.team_index == NONE)
	{
		request.player.team_index = 0;
	}

	message = create_network_game_message(_message_type_client_player_settings_request, &request, sizeof(request));

	if (message)
	{
		network_game_client_channel_send_reliable(client, message);
		success = true;
	}

	return success;
}

bool network_game_client_request_start_time_change(network_game_client *client, short request_type)
{
	match_assert(THIS_FILE, 1362, client);
	match_assert(THIS_FILE, 1363, (request_type>=0) && (request_type<NUMBER_OF_GAME_START_REQUESTS));

	if (client->state == _network_game_client_state_pregame)
	{
		message_client_game_start_request request;
		message_header *message;

		request.request_type = request_type;
		message = create_network_game_message(_message_type_client_game_start_request, &request, sizeof(request));

		if (message)
		{
			network_game_client_channel_send_reliable(client, message);
		}
	}
	else
	{
		network_event("failed to send a message_client_game_start_request because we are not in the pregame state");
	}

	return true;
}

void network_game_client_countdown_timer_update(network_game_client *client, short seconds_to_game_start)
{
	match_assert(THIS_FILE, 1389, client);

	client->seconds_to_game_start = seconds_to_game_start;
}

bool network_game_client_advertised_game_is_valid(advertised_game_data *advertised_game)
{
	bool valid = false;

	if (advertised_game->valid)
	{
		unsigned long current_time = system_milliseconds();
		long time_since_last_news = current_time - advertised_game->time_in_milliseconds_of_last_news;

		if (time_since_last_news <= NETWORK_GAME_CLIENT_GAME_ADVERTISED_GAME_TIMEOUT)
		{
			valid = true;
		}
	}

	return valid;
}

bool network_game_client_advertised_game_is_available(advertised_game_data *advertised_game)
{
	bool available = false;

	if (network_game_client_advertised_game_is_valid(advertised_game))
	{
		available = true;
	}

	return available;
}

/* ---------- private code */

static bool add_advertised_game(advertised_game_data *available_games, message_server_game_advertise *message_packet)
{
	long game_index;
	bool success = false;
	bool is_open = TEST_FLAG(message_packet->flags, _game_advertise_open_bit) && message_packet->current_number_of_machines < MAXIMUM_NETWORK_MACHINE_COUNT;
	advertised_game_data *game = NULL;

	for (game_index = 0; game_index < MAXIMUM_NETWORK_ADVERTISED_GAMES; game_index++)
	{
		advertised_game_data *current = &available_games[game_index];

		if (!network_game_client_advertised_game_is_valid(current))
		{
			csmemset(current, 0, sizeof(*current));
		}
	}

	for (game_index = 0; game_index < MAXIMUM_NETWORK_ADVERTISED_GAMES; game_index++)
	{
		advertised_game_data *current = &available_games[game_index];

		if (transport_secure_nonce_compare(&current->server_nonce, &message_packet->server_nonce))
		{
			game = current;
			break;
		}
	}

	if (!game)
	{
		for (game_index = 0; game_index < MAXIMUM_NETWORK_ADVERTISED_GAMES; game_index++)
		{
			advertised_game_data *current = &available_games[game_index];

			if (!current->valid)
			{
				game = current;
				break;
			}
		}

		if (!game && is_open)
		{
			for (game_index = 0; game_index < MAXIMUM_NETWORK_ADVERTISED_GAMES; game_index++)
			{
				advertised_game_data *current = &available_games[game_index];

				match_assert(THIS_FILE, 1492, current->valid);

				if (!current->open)
				{
					game = current;
					csmemset(game, 0, sizeof(*game));
					break;
				}
			}
		}
	}

	if (game)
	{
		game->valid = true;
		game->key = message_packet->key;
		game->key_id = message_packet->key_id;
		game->host_address = message_packet->host_address;
		game->server_nonce = message_packet->server_nonce;
		game->time_in_milliseconds_of_last_news = system_milliseconds();
		game->platform = message_packet->platform;

		if (message_packet->name[0])
		{
			ustrnzcpy(game->name, message_packet->name, MAXIMUM_NETWORK_GAME_NAME_LENGTH);
		}
		else
		{
			ustrnzcpy(game->name, L"???", MAXIMUM_NETWORK_GAME_NAME_LENGTH);
		}

		game->game_engine = message_packet->game_engine;
		csstrnzcpy(game->map_name, message_packet->map_name, sizeof(game->map_name));
		game->current_number_of_machines = message_packet->current_number_of_machines;
		game->current_number_of_players = message_packet->current_number_of_players;
		game->maximum_number_of_players = message_packet->maximum_number_of_players;
		game->score_to_win = message_packet->score_to_win;
		game->open = is_open;
		game->teams_enabled = TEST_FLAG(message_packet->flags, _game_advertise_teams_enabled_bit);
		game->terminator = game->game_engine == _game_engine_oddball && TEST_FLAG(message_packet->flags, _game_advertise_terminator_bit);
		success = true;

		network_event(
			"there is %s %s net game with %d players and %d machines",
			game->open ? "an open" : "a closed",
			game->platform == _transport_platform_xbox ? "XBox" : (game->platform == _transport_platform_pc ? "PC" : "<unknown platform>"),
			game->current_number_of_players,
			game->current_number_of_machines);
	}
	else
	{
		error(_error_silent, "not fatal, but we have to many active network games cannot add more to the list");
	}

	return success;
}

static void network_game_client_set_error(network_game_client *client, word error)
{
	match_assert(THIS_FILE, 1555, client);

	if (error >= NUMBER_OF_NETWORK_GAME_CLIENT_ERROR_CODES)
	{
		error = _network_game_client_error_unknown;
	}

	if (client->error == _network_game_client_error_none)
	{
		client->error = error;
	}
}

static bool network_game_client_idle_searching(network_game_client *client)
{
	bool success = true;
	unsigned long system_time = system_milliseconds();

	network_game_client_keep_alive(client);
	success = check_networking_and_generate_error();

	if (success == true)
	{
		network_game_server *server = global_network_game_server_get();

		if (server)
		{
			network_game_join_parameters join_parameters;
			transport_address server_address;
			advertised_game_data game = { 0 };

			transport_get_loopback_address(&server_address, NETWORK_SERVER_PORT);
			game.platform = k_transport_local_platform;
			network_game_server_get_nonce(server, &game.server_nonce);
			join_parameters.password[0] = '\0';
			network_game_generate_join_game_token(join_parameters.join_token);

			if (!network_game_client_initiate_join_game(client, &game, &join_parameters, &server_address))
			{
				success = false;
				network_event("network_game_client_initiate_join_game() failed");
			}
		}
		else
		{
			network_game_client_channel_idle(client, _network_game_client_timeout_searching);
			success = network_game_client_process_incoming_messages(client);

			if (!success)
			{
				network_event("network_game_client_process_incoming_messages() failed in network_game_client_idle_searching()");
			}

			if (success)
			{
				if (system_time - client->last_broadcast_search_time > NETWORK_GAME_CLIENT_GAME_SEARCH_INTERVAL_MILLISECONDS)
				{
					message_client_broadcast_game_search search;
					message_header *message;

					search.port = NETWORK_CLIENT_PORT;
					search.version = NETWORK_GAME_MESSAGE_VERSION;
					search.client_nonce = client->nonce;
					message = create_network_game_message(_message_type_client_broadcast_game_search, &search, sizeof(search));

					if (message)
					{
						transport_address broadcast_address;

						transport_get_broadcast_address(&broadcast_address, NETWORK_SERVER_PORT);
						network_game_client_channel_send_unreliable(client, message, &broadcast_address);
						network_event("sent out a broadcast game search packet");
						client->last_broadcast_search_time = system_time;
					}
					else
					{
						network_event("failed to create a message_client_broadcast_game_search message");
					}
				}

				if (client->pinging == true &&
					system_time - client->last_ping_time > NETWORK_GAME_CLIENT_GAME_PING_INTERVAL_MILLISECONDS)
				{
					message_client_ping ping;
					message_header *message;

					ping.timestamp = system_time;
					ping.port = NETWORK_CLIENT_PORT;
					message = create_network_game_message(_message_type_client_ping, &ping, sizeof(ping));

					if (message)
					{
						network_game_client_channel_send_unreliable(client, message, &client->ping_address);
						client->last_ping_time = system_time;
					}
					else
					{
						network_event("failed to create a message_client_ping message");
					}
				}
			}
		}
	}

	return success;
}

static bool network_game_client_idle_joining(network_game_client *client)
{
	bool success = true;

	success = check_networking_and_generate_error();

	if (success == true && network_game_client_channel_connected(client))
	{
		if (!TEST_FLAG(client->flags, _network_game_client_sent_join_request_to_server_bit))
		{
			message_client_join_game_request request;
			message_header *message;

			csmemset(&request, 0, sizeof(request));
			network_get_machine_name(request.machine_name, MAXIMUM_NETWORK_GAME_MACHINE_NAME_LENGTH);
			csmemcpy(request.join_token, client->join_parameters.join_token, sizeof(request.join_token));
			message = create_network_game_message(_message_type_client_join_game_request, &request, sizeof(request));

			if (message)
			{
				network_game_client_channel_send_reliable(client, message);
				client->flags |= FLAG(_network_game_client_sent_join_request_to_server_bit);
			}
			else
			{
				network_event("failed to create a message_client_join_game_request message");
			}
		}
	}

	if (success == true)
	{
		if (network_game_client_channel_idle(client, _network_game_client_timeout_searching))
		{
			success = network_game_client_process_incoming_messages(client);

			if (!success)
			{
				network_event("network_game_client_process_incoming_messages() failed in network_game_client_idle_joining()");
			}
		}
		else
		{
			success = false;
			network_event("connection timed out in network_game_client_idle_joining()");
		}
	}

	return success;
}

static bool network_game_client_idle_pregame(network_game_client *client)
{
	bool success = true;

	success = check_networking_and_generate_error();

	if (!success)
	{
	}
	else if (!network_game_client_channel_connected(client))
	{
		network_event("connection timed out in network_game_client_idle_pregame()");
		success = false;
	}
	else if (success)
	{
		network_game_client_update_precache_status(client);

		if (!network_game_client_channel_idle(client, _network_game_client_timeout_game))
		{
			network_event("connection timed out in network_game_client_idle_pregame()");
			success = false;
		}
		else
		{
			success = network_game_client_process_incoming_messages(client);

			if (!success)
			{
				network_event("network_game_client_process_incoming_messages() failed in network_game_client_idle_pregame()");
			}
		}
	}

	if (client->error)
	{
	}

	if (!success || !network_game_client_channel_connected(client))
	{
		success = false;
	}

	return success;
}

static void network_game_client_update_precache_status(network_game_client *client)
{
	long current_time = system_milliseconds();
	long time_of_next_check = client->last_precache_time + NETWORK_GAME_CLIENT_PRECACHE_STATUS_INTERVAL_MILLISECONDS;

	if (current_time > time_of_next_check)
	{
		client->last_precache_time = current_time;

		if (client->game.map_name[0])
		{
			bool precaching = false;
#ifdef _XBOX
			short status = cache_files_get_file_status(client->game.map_name);

			if (status != _cache_file_failed_to_load && status != _cache_file_loaded)
			{
				precaching = true;
			}
#endif

			if (!precaching)
			{
				message_client_map_is_precached_pregame precached_message = { 0 };
				message_header *message;

				strncpy(precached_message.map_name, client->game.map_name, sizeof(precached_message.map_name));
				message = create_network_game_message(_message_type_client_map_is_precached_pregame, &precached_message, sizeof(precached_message));

				if (message)
				{
					network_game_client_channel_send_reliable(client, message);
				}
			}
		}
	}
}

static bool network_game_client_idle_ingame(network_game_client *client)
{
	bool success = true;

	if (!network_game_client_channel_connected(client))
	{
		error(_error_silent, "new idle in game abort hit");
		success = false;
	}
	else if (!network_game_is_splitscreen_local())
	{
		bool connection_going_stale = network_game_client_channel_going_stale(client);

		if (!transport_network_available())
		{
			network_event("network connection went down (idle in game)!");
			success = false;
		}
		else if (connection_going_stale && !client->connection_going_stale)
		{
			char controller_index;

			for (controller_index = players_first_active_controller();
				controller_index != k_no_controller;
				controller_index = players_next_active_controller(controller_index))
			{
			}

			network_event("network client connection has been silent for a dangerously long amount of time");
		}

		client->connection_going_stale = connection_going_stale;
	}

	if (success == true)
	{
		long timeout_type = network_game_client_game_completed_initial_startup(client) ? _network_game_client_timeout_ingame : _network_game_client_timeout_game_start;

		if (network_game_client_channel_idle(client, timeout_type))
		{
			success = network_game_client_process_incoming_messages(client);

			if (!network_game_client_process_incoming_messages(client))
			{
				network_event("network_game_client_process_incoming_messages() failed in network_game_client_idle_ingame()");
				success = false;
			}
		}
		else
		{
			network_event("connection timed out in network_game_client_idle_ingame()");
			success = false;

			if (!network_game_client_channel_connected(client))
			{
				error(_error_silent, "new2 idle in game abort hit");
				success = false;
			}
		}
	}

	return success;
}

static bool network_game_client_idle_postgame(network_game_client *client)
{
	bool success = check_networking_and_generate_error();

	if (!success)
	{
	}
	else if (!network_game_client_channel_idle(client, _network_game_client_timeout_game))
	{
		network_event("connection timed out in network_game_client_idle_postgame()");
		success = false;
	}
	else
	{
		success = network_game_client_process_incoming_messages(client);

		if (!success)
		{
			network_event("network_game_client_process_incoming_messages() failed in network_game_client_idle_postgame()");
		}
	}

	if (!success || !network_game_client_channel_connected(client))
	{
		success = false;
	}

	return success;
}

static bool network_game_client_process_incoming_messages(network_game_client *client)
{
	byte message_buffer[NETWORK_GAME_CLIENT_MESSAGE_BUFFER_SIZE];
	message_header *message = (message_header *)message_buffer;
	transport_address source_address;
	word message_size;
	bool success = true;

	while (network_game_client_channel_read(client, message, sizeof(message_buffer), &message_size, &source_address))
	{
		if (!network_game_client_handle_message(client, message, message_size, &source_address))
		{
			network_event("network_game_client_handle_message() failed in network_game_client_process_incoming_messages()");
			success = false;
			break;
		}
	}

	return success;
}

static bool check_networking_and_generate_error(void)
{
	bool network_available = true;

	if (!network_game_is_splitscreen_local())
	{
		network_available = transport_network_available();

		if (!network_available)
		{
			error(_error_silent, "network connection went down!");
		}
	}

	return network_available;
}

static bool network_game_client_channel_create(network_game_client *client)
{
	unsigned long channel_flags = FLAG(_network_channel_delivery_notification_bit) | FLAG(_network_channel_reliable_messages_bit) | FLAG(_network_channel_simulation_bit);

	match_assert(THIS_FILE, 1984, client);
	match_assert(THIS_FILE, 1985, client->channel_index==NONE);

	client->channel_index = network_channel_new("server", channel_flags);

	return client->channel_index != NONE;
}

static void network_game_client_channel_delete(network_game_client *client)
{
	match_assert(THIS_FILE, 1995, client);

	if (client->channel_index != NONE)
	{
		network_channel_delete(client->channel_index);
		client->channel_index = NONE;
	}
}

static void network_game_client_channel_keep_alive(network_game_client *client)
{
	if (network_game_client_channel_connected(client))
	{
		c_network_channel *channel = network_channel_get(client->channel_index);

		channel->reset_activity_times();
	}
}

static bool network_game_client_channel_exists(network_game_client *client)
{
	match_assert(THIS_FILE, 2022, client);

	return client->channel_index != NONE;
}

static bool network_game_client_channel_connected(network_game_client *client)
{
	bool connected = false;

	if (network_game_client_channel_exists(client) && !network_game_client_channel_closed(client))
	{
		c_network_channel *channel = network_channel_get(client->channel_index);

		connected = channel->connected();
	}

	return connected;
}

static bool network_game_client_channel_closed(network_game_client *client)
{
	c_network_channel *channel;

	match_assert(THIS_FILE, 2031, client);

	channel = network_channel_get(client->channel_index);

	return channel->closed();
}

static bool network_game_client_channel_going_stale(network_game_client *client)
{
	bool going_stale = false;

	if (network_game_client_channel_connected(client))
	{
		c_network_channel *channel = network_channel_get(client->channel_index);
		long time_since_last_ack = network_time_since(channel->last_acknowledgement_activity());

		going_stale = time_since_last_ack >= NETWORK_GAME_CLIENT_GOING_STALE_MILLISECONDS;
	}

	return going_stale;
}

static void network_game_client_channel_get_remote_address(network_game_client *client, transport_address *address)
{
	c_network_channel *channel;

	match_assert(THIS_FILE, 2075, client);

	channel = network_channel_get(client->channel_index);

	if (channel->get_remote_address(address))
	{
	}
	else
	{
		csmemset(address, 0, sizeof(*address));
	}
}

static bool network_game_client_channel_open(network_game_client *client, transport_address const *address)
{
	c_network_channel *channel;
	bool success = false;

	match_assert(THIS_FILE, 2098, client);

	channel = network_channel_get(client->channel_index);

	if (transport_address_valid(address) && channel->closed())
	{
		if (transport_address_is_loopback(address))
		{
			network_game_server *server = global_network_game_server_get();
			transport_address loopback_address;

			match_assert(THIS_FILE, 2108, server);

			transport_get_loopback_address(&loopback_address, NETWORK_SERVER_PORT);

			if (network_game_server_desire_new_client(server, &loopback_address))
			{
				unsigned long channel_flags = FLAG(_network_channel_delivery_notification_bit) | FLAG(_network_channel_reliable_messages_bit) | FLAG(_network_channel_simulation_bit);
				char const *server_channel_name = NULL;
				long server_channel_index;

				server_channel_name = "cli-local";
				server_channel_index = network_channel_new(server_channel_name, channel_flags);

				if (server_channel_index != NONE)
				{
					c_network_channel *server_channel = network_channel_get(server_channel_index);

					channel->open_loopback(true);
					server_channel->open_loopback(false);

					if (network_game_server_add_new_client(server, &loopback_address, NULL, server_channel_index))
					{
						success = true;
					}
					else
					{
						error(_error_silent, "### NET network_game_client_channel_open: unable to add local client to the local server!");
						network_channel_delete(server_channel_index);
						channel->close(_network_channel_reason_connect_refuse);
					}
				}
				else
				{
					error(_error_silent, "### NET network_game_client_channel_open: no channels free to connect to local server!");
				}
			}
			else
			{
				error(_error_silent, "### NET network_game_client_channel_open: local server does not want connections!");
			}
		}
		else
		{
			channel->open(address, true);
			success = true;
		}
	}

	return success;
}

static void network_game_client_channel_close(network_game_client *client)
{
	c_network_channel *channel;

	match_assert(THIS_FILE, 2171, client);

	channel = network_channel_get(client->channel_index);

	if (!channel->closed())
	{
		channel->close(_network_channel_reason_session_ended);
	}
}

static void network_game_client_channel_send_unreliable(network_game_client *client, message_header *message, transport_address const *address)
{
	c_network_message_gateway *message_gateway = network_message_gateway_get();
	s_network_message_raw_data raw_message;

	match_assert(THIS_FILE, 2189, client);
	match_assert(THIS_FILE, 2190, message);
	match_assert(THIS_FILE, 2191, transport_address_valid(address));

	if (pack_network_game_message_into_raw_message(message, &raw_message))
	{
		message_gateway->send_message_directed(
			address,
			_network_message_raw_data,
			raw_message.header.raw_message_size + sizeof(s_network_message_raw_data_header),
			&raw_message);
	}
	else
	{
		error(
			_error_silent,
			"### NET network_game_client_channel_send_unreliable: could not send message (type %d size %d)",
			GET_MESSAGE_TYPE(*message),
			GET_MESSAGE_SIZE(*message));
	}
}

static void network_game_client_channel_send_reliable(network_game_client *client, message_header *message)
{
	c_network_channel *channel;

	match_assert(THIS_FILE, 2214, client);
	match_assert(THIS_FILE, 2215, message);

	channel = network_channel_get(client->channel_index);

	if (channel->connected())
	{
		s_network_message_raw_data raw_message;

		if (g_network_test_legacy_update_client_latency)
		{
			short message_size = GET_MESSAGE_SIZE(*message);
			short packet_type = GET_MESSAGE_PACKET_TYPE(message, message_size);

			if (packet_type == _message_type_client_game_update)
			{
				static long update_count;
				message_client_game_update update;

				update_count++;
				message_size -= sizeof(*message);

				if (decode_network_game_message(&update, message + 1, &message_size, &packet_type))
				{
					if (update_count % NETWORK_GAME_CLIENT_LATENCY_TEST_UPDATES == 0)
					{
						s_network_message_test test_message;

						test_message.in_sequence = false;
						test_message.identifier = update_count / NETWORK_GAME_CLIENT_LATENCY_TEST_UPDATES;
						channel->send_message(_network_message_test, sizeof(test_message), &test_message);
					}
				}
			}
		}

		if (pack_network_game_message_into_raw_message(message, &raw_message))
		{
			channel->send_message(
				_network_message_raw_data,
				raw_message.header.raw_message_size + sizeof(s_network_message_raw_data_header),
				&raw_message);
		}
		else
		{
			error(
				_error_silent,
				"### NET network_game_client_channel_send_reliable: could not send message (type %d size %d)",
				GET_MESSAGE_TYPE(*message),
				GET_MESSAGE_SIZE(*message));
		}
	}
}

static bool network_game_client_channel_read(network_game_client *client, message_header *message, word buffer_size, word *message_size, transport_address *source_address)
{
	return false;
}

static bool network_game_client_channel_idle(network_game_client *client, long timeout_type)
{
	c_network_channel *channel;
	bool has_timed_out = false;

	match_assert(THIS_FILE, 2290, client);

	channel = network_channel_get(client->channel_index);

	if (channel->is_loopback_client() || channel->is_loopback_server())
	{
	}
	else if (channel->connected())
	{
		long milliseconds_since_receive = network_time_since(channel->last_receive_activity());
		long milliseconds_since_acknowledgement = network_time_since(channel->last_acknowledgement_activity());

		switch (timeout_type)
		{
		case _network_game_client_timeout_none:
			break;

		case _network_game_client_timeout_searching:
			if (milliseconds_since_receive >= NETWORK_GAME_CLIENT_SEARCHING_TIMEOUT_MILLISECONDS)
			{
				has_timed_out = true;
				error(
					_error_silent,
					"client channel 'searching' timeout: last receive at %d, time since %d > %d",
					channel->last_receive_activity(),
					milliseconds_since_receive,
					NETWORK_GAME_CLIENT_SEARCHING_TIMEOUT_MILLISECONDS);
			}

			break;

		case _network_game_client_timeout_game:
#ifndef _XBOX
			if (milliseconds_since_receive >= NETWORK_GAME_CLIENT_GAME_UI_TIMEOUT_MILLISECONDS)
			{
				has_timed_out = true;
				error(
					_error_silent,
					"client channel 'game-ui' timeout: last receive at %d, time since %d > %d",
					channel->last_receive_activity(),
					milliseconds_since_receive,
					NETWORK_GAME_CLIENT_GAME_UI_TIMEOUT_MILLISECONDS);
			}

			break;

#endif
		case _network_game_client_timeout_ingame:
			if (milliseconds_since_receive >= NETWORK_GAME_CLIENT_GAME_TIMEOUT_MILLISECONDS)
			{
				has_timed_out = true;
				error(
					_error_silent,
					"client channel 'game' timeout: last receive at %d, time since %d > %d",
					channel->last_receive_activity(),
					milliseconds_since_receive,
					NETWORK_GAME_CLIENT_GAME_TIMEOUT_MILLISECONDS);
			}
			else if (milliseconds_since_acknowledgement >= NETWORK_GAME_CLIENT_GAME_ACKNOWLEDGEMENT_TIMEOUT_MILLISECONDS)
			{
				has_timed_out = true;
				error(
					_error_silent,
					"client channel 'game' timeout: last ack at %d, time since %d > %d",
					channel->last_acknowledgement_activity(),
					milliseconds_since_acknowledgement,
					NETWORK_GAME_CLIENT_GAME_ACKNOWLEDGEMENT_TIMEOUT_MILLISECONDS);
			}

			break;

		case _network_game_client_timeout_game_start:
			if (milliseconds_since_receive >= NETWORK_GAME_CLIENT_GAME_START_TIMEOUT_MILLISECONDS)
			{
				has_timed_out = true;
				error(
					_error_silent,
					"client channel 'game-start' timeout: last receive at %d, time since %d > %d",
					channel->last_receive_activity(),
					milliseconds_since_receive,
					NETWORK_GAME_CLIENT_GAME_START_TIMEOUT_MILLISECONDS);
			}

			break;

		default:
			match_unreachable(THIS_FILE, 2365);
			break;
		}
	}

	if (network_globals.disable_timeout)
	{
		has_timed_out = false;
	}

	if (has_timed_out)
	{
		channel->close(_network_channel_reason_session_timeout);
	}

	return !channel->closed();
}
