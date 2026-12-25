/* ---------- headers */

#include "cseries/cseries.h"
#include "camera/director.h"
#include "camera/observer.h"
#include "cseries/cseries_errors.h"
#include "cseries/cseries_windows.h"
#include "game/game.h"
#include "game/players.h"
#include "main/main.h"
#include "math/real_math.h"
#include "memory/data_packet_groups.h"
#include "networking/tools/remote_command.h"
#include "networking/transport/transport.h"
#include "networking/transport/transport_address.h"
#include "networking/transport/transport_dns_winsock.h"
#include "networking/transport/transport_endpoint_winsock.h"
#include "objects/lights.h"
#include "objects/object_placement.h"
#include "objects/object_scenario_definitions.h"
#include "scenario/scenario.h"
#include "scenario/scenario_lights.h"
#include "tag_files/tag_groups.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The game only has the functions: the scenario can be changed where there are tags. */
#ifdef TAG_BUILD

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\networking\\remote_command.cpp"

enum
{
	_remote_command_map_reset = 0,
	_remote_command_map_synch,
	_remote_command_camera,
	_remote_command_add_object,
	_remote_command_modify_object,
	_remote_command_delete_object,
	_remote_command_sound_command,
	_remote_command_hs_expression,
	_remote_command_tag_placement,
	NUMBER_OF_REMOTE_COMMANDS
};

enum
{
	REMOTE_COMMAND_CHUNK_SIZE = 32,
	REMOTE_COMMAND_PORT = 1030,
	REMOTE_COMMAND_PACKET_VERSION = 1,
	MAXIMUM_REMOTE_COMMAND_PACKET_HEADER_SIZE = 32,
	MAXIMUM_DECODED_REMOTE_COMMAND_PACKET_SIZE = 1024,
	MAXIMUM_ENCODED_REMOTE_COMMAND_PACKET_SIZE = 1024,
	MAXIMUM_REMOTE_COMMAND_PAYLOAD_SIZE = 65536,
	MAXIMUM_REMOTE_HS_EXPRESSION_LENGTH = 1024,
	REMOTE_COMMAND_HEADER_START = '>',
	REMOTE_COMMAND_HEADER_PAYLOAD = ':',
	REMOTE_COMMAND_HEADER_END = '/',
	REMOTE_COMMAND_HEADER_TAG_LENGTH = 3
};

enum
{
	_packet_class_remote_command = 0,
	NUMBER_OF_REMOTE_COMMAND_PACKET_CLASSES
};

enum
{
	_remote_placement_light = 0,
	_remote_placement_object,
	NUMBER_OF_REMOTE_PLACEMENT_TYPES
};

/* ---------- types */

struct remote_synchronize_map
{
	short bsp_index;
};

struct remote_object_add
{
	long placement_type;
	long object_type;
	long new_count;
};

struct remote_object_modify
{
	long placement_type;
	long object_type;
	long current_count;
	long datum_index;
	long palette_index;
	char palette_name[256];
};

struct remote_object_delete
{
	long placement_type;
	long object_type;
	long original_count;
	long datum_index;
};

struct remote_sound_command_data
{
	long sound_command;
};

struct remote_hs_expression
{
	char expression[MAXIMUM_REMOTE_HS_EXPRESSION_LENGTH + 1];
};

struct remote_tag_placement_data
{
	unsigned long group_tag;
	char tag_path[256];
};

/* what the scenario can place, and how a remote command changes it */
struct remote_placement_definition
{
	long placement_type;
	char const *name;
	bool (*find_block)(long type, tag_block **block, tag_block **palette, long *element_size);
	bool (*apply_addition)(long type);
	bool (*apply_modification)(long type, long datum_index, void const *placement_data);
	bool (*apply_update)(long type, long datum_index);
	bool (*apply_deletion)(long type, long datum_index);
};

struct remote_command_globals_s
{
	transport_endpoint *send_endpoint;
	transport_endpoint *receive_endpoint;
	transport_endpoint *listen_endpoint;
	long reception_header_size;
	char reception_header_buffer[MAXIMUM_REMOTE_COMMAND_PACKET_HEADER_SIZE];
	long reception_packet_total_size;
	long reception_packet_payload_size;
	long reception_packet_received;
	char reception_packet_buffer[MAXIMUM_ENCODED_REMOTE_COMMAND_PACKET_SIZE + MAXIMUM_REMOTE_COMMAND_PAYLOAD_SIZE];
	long last_camera_sync_milliseconds;
	observer_result last_camera_synch_state;
	long last_light_modify_index;
	long last_light_modify_time;
	s_scenario_light last_light_modify_state;
};

/* ---------- prototypes */

void *tag_block_get_element(tag_block const *block, long index);
long tag_block_add_element(tag_block *block);
void tag_block_delete_element(tag_block *block, long index);

static void remote_command_disconnect(void);
static bool remote_command_send_encoded(long encoded_command_size, void const *encoded_command_buffer, long payload_size, void const *payload);
static bool remote_command_process_received_chunk(char *buffer, long buffer_length);
static bool remote_command_process_command(long command_type, void const *command_buffer, long payload_size, void const *payload);
static remote_placement_definition const *remote_placement_definition_get(long placement_type);
static bool remote_placement_add(long placement_type, long type, long new_count);
static bool remote_placement_modify(long placement_type, long type, long current_count, long datum_index);
static bool remote_placement_delete(long placement_type, long type, long original_count, long datum_index);
static bool find_scenario_datum_block(long type, tag_block **block, tag_block **palette, long *element_size);
static bool apply_object_addition(long type);
static bool apply_object_modification(long type, long datum_index, void const *placement_data);
static bool apply_object_update(long type, long datum_index);
static bool apply_object_deletion(long type, long datum_index);
static bool find_light_block(long type, tag_block **block, tag_block **palette, long *element_size);
static bool apply_light_addition(long type);
static bool apply_light_modification(long type, long scenario_light_index, void const *placement_data);
static bool apply_light_update(long type, long scenario_light_index);
static bool apply_light_deletion(long type, long scenario_light_index);

/* ---------- globals */

extern char const *REMOTE_COMMAND_HEADER_TAG;
char const *REMOTE_COMMAND_HEADER_TAG = "RCN";

static remote_command_globals_s remote_command_globals;

static remote_placement_definition const remote_placement_definitions[NUMBER_OF_REMOTE_PLACEMENT_TYPES] =
{
	{ _remote_placement_light, "light", find_light_block, apply_light_addition, apply_light_modification, apply_light_update, apply_light_deletion },
	{ _remote_placement_object, "object", find_scenario_datum_block, apply_object_addition, apply_object_modification, apply_object_update, apply_object_deletion },
};

static data_packet_field remote_command_packet_map_reset_fields[] =
{
	{ __pack_end },
};

static data_packet_definition remote_command_packet_map_reset =
{
	"remote_command_packet_map_reset",
	0,
	0,
	REMOTE_COMMAND_PACKET_VERSION,
	remote_command_packet_map_reset_fields,
};

static data_packet_field remote_command_packet_map_synch_fields[] =
{
	{ __pack_short, 1 },
	{ __pack_end },
};

static data_packet_definition remote_command_packet_map_synch =
{
	"remote_command_packet_map_synch",
	0,
	sizeof(remote_synchronize_map),
	REMOTE_COMMAND_PACKET_VERSION,
	remote_command_packet_map_synch_fields,
};

static data_packet_field remote_command_packet_camera_fields[] =
{
	{ __pack_long, 3 },
	{ __pack_long, 1 },
	{ __pack_short, 2 },
	{ __pack_long, 3 },
	{ __pack_long, 3 },
	{ __pack_long, 3 },
	{ __pack_long, 1 },
	{ __pack_end },
};

static data_packet_definition remote_command_packet_camera =
{
	"remote_command_packet_camera",
	0,
	sizeof(observer_result),
	REMOTE_COMMAND_PACKET_VERSION,
	remote_command_packet_camera_fields,
};

static data_packet_field remote_command_packet_add_object_fields[] =
{
	{ __pack_long, 1 },
	{ __pack_long, 1 },
	{ __pack_long, 1 },
	{ __pack_end },
};

static data_packet_definition remote_command_packet_add_object =
{
	"remote_command_packet_add_object",
	0,
	sizeof(remote_object_add),
	REMOTE_COMMAND_PACKET_VERSION,
	remote_command_packet_add_object_fields,
};

static data_packet_field remote_command_packet_modify_object_fields[] =
{
	{ __pack_long, 1 },
	{ __pack_long, 1 },
	{ __pack_long, 1 },
	{ __pack_long, 1 },
	{ __pack_long, 1 },
	{ __pack_string, 255 },
	{ __pack_end },
};

static data_packet_definition remote_command_packet_modify_object =
{
	"remote_command_packet_modify_object",
	0,
	sizeof(remote_object_modify),
	REMOTE_COMMAND_PACKET_VERSION,
	remote_command_packet_modify_object_fields,
};

static data_packet_field remote_command_packet_delete_object_fields[] =
{
	{ __pack_long, 1 },
	{ __pack_long, 1 },
	{ __pack_long, 1 },
	{ __pack_long, 1 },
	{ __pack_end },
};

static data_packet_definition remote_command_packet_delete_object =
{
	"remote_command_packet_delete_object",
	0,
	sizeof(remote_object_delete),
	REMOTE_COMMAND_PACKET_VERSION,
	remote_command_packet_delete_object_fields,
};

static data_packet_field remote_command_packet_sound_command_fields[] =
{
	{ __pack_long, 1 },
	{ __pack_end },
};

static data_packet_definition remote_command_packet_sound_command =
{
	"remote_command_packet_sound_command",
	0,
	sizeof(remote_sound_command_data),
	REMOTE_COMMAND_PACKET_VERSION,
	remote_command_packet_sound_command_fields,
};

static data_packet_field remote_command_packet_hs_expression_fields[] =
{
	{ __pack_string, MAXIMUM_REMOTE_HS_EXPRESSION_LENGTH },
	{ __pack_end },
};

static data_packet_definition remote_command_packet_hs_expression =
{
	"remote_command_packet_hs_expression",
	0,
	sizeof(remote_hs_expression),
	REMOTE_COMMAND_PACKET_VERSION,
	remote_command_packet_hs_expression_fields,
};

static data_packet_field remote_command_packet_tag_placement_fields[] =
{
	{ __pack_long, 1 },
	{ __pack_string, 255 },
	{ __pack_end },
};

static data_packet_definition remote_command_packet_tag_placement =
{
	"remote_command_packet_tag_placement",
	0,
	sizeof(remote_tag_placement_data),
	REMOTE_COMMAND_PACKET_VERSION,
	remote_command_packet_tag_placement_fields,
};

static data_packet_group_packet remote_command_packets_group_packets[NUMBER_OF_REMOTE_COMMANDS] =
{
	{ _packet_class_remote_command, &remote_command_packet_map_reset },
	{ _packet_class_remote_command, &remote_command_packet_map_synch },
	{ _packet_class_remote_command, &remote_command_packet_camera },
	{ _packet_class_remote_command, &remote_command_packet_add_object },
	{ _packet_class_remote_command, &remote_command_packet_modify_object },
	{ _packet_class_remote_command, &remote_command_packet_delete_object },
	{ _packet_class_remote_command, &remote_command_packet_sound_command },
	{ _packet_class_remote_command, &remote_command_packet_hs_expression },
	{ _packet_class_remote_command, &remote_command_packet_tag_placement },
};

static data_packet_group_definition remote_command_packets_group =
{
	"remote_command_packets_group",
	NUMBER_OF_REMOTE_COMMANDS,
	NUMBER_OF_REMOTE_COMMAND_PACKET_CLASSES,
	MAXIMUM_DECODED_REMOTE_COMMAND_PACKET_SIZE,
	MAXIMUM_ENCODED_REMOTE_COMMAND_PACKET_SIZE,
	remote_command_packets_group_packets,
};

/* ---------- public code */

void remote_command_initialize(void)
{
	remote_command_globals.reception_header_size = NONE;
	remote_command_globals.last_light_modify_index = NONE;
}

void remote_command_dispose(void)
{
	remote_command_disconnect();
	if (remote_command_globals.listen_endpoint != NULL)
	{
		transport_endpoint_delete(remote_command_globals.listen_endpoint);
		remote_command_globals.listen_endpoint = NULL;
	}
}

static void remote_command_disconnect(void)
{
	if (remote_command_globals.receive_endpoint == remote_command_globals.send_endpoint)
	{
		remote_command_globals.send_endpoint = NULL;
	}
	if (remote_command_globals.receive_endpoint != NULL)
	{
		transport_endpoint_delete(remote_command_globals.receive_endpoint);
		remote_command_globals.receive_endpoint = NULL;
	}
	if (remote_command_globals.send_endpoint != NULL)
	{
		transport_endpoint_delete(remote_command_globals.send_endpoint);
		remote_command_globals.send_endpoint = NULL;
	}
}

bool remote_command_connect(char const *client_name)
{
	bool success = false;
	dns_result client;

	remote_command_disconnect();

	csmemset(&client, 0, sizeof(client));
	strncpy(client.name, client_name, sizeof(client.name) - 1);

	if (transport_dns_name_to_address(&client))
	{
		transport_endpoint *endpoint = transport_endpoint_create(_transport_type_tcp);

		if (endpoint != NULL)
		{
			client.addresses[0].port = REMOTE_COMMAND_PORT;

			if (transport_endpoint_connect(endpoint, &client.addresses[0]))
			{
				remote_command_globals.send_endpoint = endpoint;
				remote_command_globals.receive_endpoint = endpoint;
				success = true;
			}
			else
			{
				transport_endpoint_delete(endpoint);
			}
		}
	}

	return success;
}

bool remote_command_send(long command_type, void const *command_structure, long payload_size, void const *payload)
{
	bool success = false;

	match_assert(THIS_FILE, 674, (command_type >= 0) && (command_type < NUMBER_OF_REMOTE_COMMANDS));

	if (remote_command_globals.send_endpoint != NULL)
	{
		short encoded_packet_size = MAXIMUM_ENCODED_REMOTE_COMMAND_PACKET_SIZE;
		char encoded_packet[MAXIMUM_ENCODED_REMOTE_COMMAND_PACKET_SIZE];

		if (data_packet_group_encode_packet(&remote_command_packets_group, (void *)command_structure, encoded_packet, &encoded_packet_size, (short)command_type, REMOTE_COMMAND_PACKET_VERSION))
		{
			success = remote_command_send_encoded(encoded_packet_size, encoded_packet, payload_size, payload);
		}
		else
		{
			error(_error_silent, "### ERROR remote command couldn't encode packet type %d (%s)", command_type, data_packet_groups_get_error());
		}
	}

	return success;
}

static bool remote_command_send_encoded(long encoded_command_size, void const *encoded_command_buffer, long payload_size, void const *payload)
{
	bool success = false;

	match_assert(THIS_FILE, 628, (encoded_command_size > 0) && (encoded_command_size <= MAXIMUM_ENCODED_REMOTE_COMMAND_PACKET_SIZE));
	match_assert(THIS_FILE, 629, encoded_command_buffer);
	match_assert(THIS_FILE, 631, ((payload_size == 0) && (payload == NULL)) || ((payload_size > 0) && (payload_size <= MAXIMUM_REMOTE_COMMAND_PAYLOAD_SIZE) && (payload != NULL)));

	if (remote_command_globals.send_endpoint != NULL)
	{
		char packet[MAXIMUM_REMOTE_COMMAND_PACKET_HEADER_SIZE + MAXIMUM_ENCODED_REMOTE_COMMAND_PACKET_SIZE + MAXIMUM_REMOTE_COMMAND_PAYLOAD_SIZE];
		long packet_size = 0;

		packet_size += _snprintf(
			packet,
			MAXIMUM_REMOTE_COMMAND_PACKET_HEADER_SIZE,
			"%c%s%d:%d%c",
			REMOTE_COMMAND_HEADER_START,
			REMOTE_COMMAND_HEADER_TAG,
			encoded_command_size + payload_size,
			payload_size,
			REMOTE_COMMAND_HEADER_END);
		csmemcpy(packet + packet_size, encoded_command_buffer, encoded_command_size);
		packet_size += encoded_command_size;
		if (payload_size > 0)
		{
			csmemcpy(packet + packet_size, payload, payload_size);
			packet_size += payload_size;
		}

		short bytes_written = transport_endpoint_write(remote_command_globals.send_endpoint, packet, (short)packet_size);

		success = bytes_written > 0;
		if (!success)
		{
			error(_error_silent, "### lost connection to remote xbox");
			remote_command_disconnect();
		}
	}

	return success;
}

void remote_command_process(void)
{
	if (remote_command_globals.receive_endpoint != NULL)
	{
		while (transport_endpoint_connected(remote_command_globals.receive_endpoint) &&
			transport_endpoint_readable(remote_command_globals.receive_endpoint))
		{
			char buffer[REMOTE_COMMAND_CHUNK_SIZE];
			short buffer_length = transport_endpoint_read(remote_command_globals.receive_endpoint, buffer, sizeof(buffer));

			if (buffer_length <= 0)
			{
				error(_error_silent, "### lost connection to remote host");
				remote_command_disconnect();
				break;
			}
			else if (!remote_command_process_received_chunk(buffer, buffer_length))
			{
				error(_error_silent, "### ERROR remote command client couldn't process received command");
				remote_command_disconnect();
				break;
			}
		}
	}
}

static bool remote_command_process_received_chunk(char *buffer, long buffer_length)
{
	bool success = true;
	long buffer_index = 0;

	while (buffer_index < buffer_length)
	{
		while (buffer_index < buffer_length && remote_command_globals.reception_packet_total_size == 0)
		{
			char input_character = buffer[buffer_index++];

			if (input_character == REMOTE_COMMAND_HEADER_START)
			{
				remote_command_globals.reception_header_size = 0;
			}
			else if (input_character == REMOTE_COMMAND_HEADER_END && remote_command_globals.reception_header_size > 0)
			{
				char const *header = remote_command_globals.reception_header_buffer;

				remote_command_globals.reception_header_buffer[remote_command_globals.reception_header_size] = '\0';
				if (header[0] == REMOTE_COMMAND_HEADER_START && strncmp(&header[1], REMOTE_COMMAND_HEADER_TAG, REMOTE_COMMAND_HEADER_TAG_LENGTH) == 0)
				{
					char const *packet_length_string = &header[1 + REMOTE_COMMAND_HEADER_TAG_LENGTH];
					char const *payload_length_string = strchr(packet_length_string, REMOTE_COMMAND_HEADER_PAYLOAD);
					long packet_length = atoi(packet_length_string);
					long payload_size = payload_length_string != NULL ? atoi(payload_length_string + 1) : 0;
					long encoded_packet_length = packet_length - payload_size;

					if (encoded_packet_length > 0 && encoded_packet_length <= MAXIMUM_ENCODED_REMOTE_COMMAND_PACKET_SIZE &&
						payload_size >= 0 && payload_size <= MAXIMUM_REMOTE_COMMAND_PAYLOAD_SIZE)
					{
						remote_command_globals.reception_packet_total_size = packet_length;
						remote_command_globals.reception_packet_payload_size = payload_size;
						remote_command_globals.reception_packet_received = 0;
					}
				}
				remote_command_globals.reception_header_size = NONE;
			}

			if (remote_command_globals.reception_header_size >= 0)
			{
				if (remote_command_globals.reception_header_size < MAXIMUM_REMOTE_COMMAND_PACKET_HEADER_SIZE - 1)
				{
					remote_command_globals.reception_header_buffer[remote_command_globals.reception_header_size++] = input_character;
				}
				else
				{
					remote_command_globals.reception_header_size = NONE;
				}
			}
		}

		if (remote_command_globals.reception_packet_total_size > 0)
		{
			long expected_length = remote_command_globals.reception_packet_total_size - remote_command_globals.reception_packet_received;
			long add_length = MIN(expected_length, buffer_length - buffer_index);

			csmemcpy(&remote_command_globals.reception_packet_buffer[remote_command_globals.reception_packet_received], &buffer[buffer_index], add_length);
			buffer_index += add_length;
			remote_command_globals.reception_packet_received += add_length;

			if (remote_command_globals.reception_packet_received == remote_command_globals.reception_packet_total_size)
			{
				long payload_size = remote_command_globals.reception_packet_payload_size;
				long payload_offset = remote_command_globals.reception_packet_total_size - payload_size;
				short encoded_packet_size = (short)payload_offset;
				short packet_type;
				short packet_version;
				char decoded_packet[MAXIMUM_DECODED_REMOTE_COMMAND_PACKET_SIZE];

				if (data_packet_group_decode_packet(&remote_command_packets_group, decoded_packet, remote_command_globals.reception_packet_buffer, &encoded_packet_size, &packet_type, &packet_version, _packet_class_remote_command))
				{
					void const *payload = payload_size > 0 ? &remote_command_globals.reception_packet_buffer[payload_offset] : NULL;

					if (!remote_command_process_command(packet_type, decoded_packet, payload_size, payload))
					{
						error(_error_silent, "### ERROR remote command client couldn't process command type %d (range [0, %d)", packet_type, NUMBER_OF_REMOTE_COMMANDS);
					}
				}
				else
				{
					error(_error_silent, "### ERROR remote command client couldn't decode packet; reason '%s'", data_packet_groups_get_error());
					success = false;
				}

				remote_command_globals.reception_header_size = NONE;
				remote_command_globals.reception_packet_total_size = 0;
				remote_command_globals.reception_packet_payload_size = 0;
				remote_command_globals.reception_packet_received = 0;
			}
		}
	}

	return success;
}

static bool remote_command_process_command(long command_type, void const *command_buffer, long payload_size, void const *payload)
{
	bool success = false;

	if (game_in_progress())
	{
		switch (command_type)
		{
		case _remote_command_map_reset:
			main_reset_map();
			success = true;
			break;

		case _remote_command_camera:
			director_synchronize_with_remote_camera((observer_result const *)command_buffer);
			remote_command_globals.last_camera_sync_milliseconds = system_milliseconds();
			success = true;
			break;

		case _remote_command_add_object:
			{
				remote_object_add const *command = (remote_object_add const *)command_buffer;
				remote_placement_definition const *definition = remote_placement_definition_get(command->placement_type);

				if (definition != NULL)
				{
					success = definition->apply_addition(command->object_type);
				}
			}
			break;

		case _remote_command_modify_object:
			{
				remote_object_modify const *command = (remote_object_modify const *)command_buffer;
				remote_placement_definition const *definition = remote_placement_definition_get(command->placement_type);
				tag_block *block;
				tag_block *palette;
				long element_size;

				if (definition != NULL &&
					definition->find_block(command->object_type, &block, &palette, &element_size) &&
					payload_size == element_size &&
					command->datum_index >= 0 && command->datum_index < block->count)
				{
					success = definition->apply_modification(command->object_type, command->datum_index, payload) &&
						definition->apply_update(command->object_type, command->datum_index);
				}
			}
			break;

		case _remote_command_delete_object:
			{
				remote_object_delete const *command = (remote_object_delete const *)command_buffer;
				remote_placement_definition const *definition = remote_placement_definition_get(command->placement_type);

				if (definition != NULL)
				{
					success = definition->apply_deletion(command->object_type, command->datum_index);
				}
			}
			break;
		}
	}

	return success;
}

bool remote_scenario_update(void)
{
	remote_synchronize_map command;

	command.bsp_index = global_structure_bsp_index_get();

	return remote_command_send(_remote_command_map_synch, &command, 0, NULL);
}

bool remote_camera_update(long user_index, observer_result const *result)
{
	bool success = false;

	if (user_index == players_first_active_user() && csmemcmp(result, &remote_command_globals.last_camera_synch_state, sizeof(*result)) != 0)
	{
		success = remote_command_send(_remote_command_camera, result, 0, NULL);
		remote_command_globals.last_camera_synch_state = *result;
	}

	return success;
}

void remote_camera_force_update(void)
{
	long user_index = players_first_active_user();

	if (user_index != NONE)
	{
		remote_command_send(_remote_command_camera, observer_get_camera(user_index), 0, NULL);
	}
}

static remote_placement_definition const *remote_placement_definition_get(long placement_type)
{
	remote_placement_definition const *definition = NULL;

	if (placement_type >= 0 && placement_type < NUMBER_OF_REMOTE_PLACEMENT_TYPES)
	{
		definition = &remote_placement_definitions[placement_type];
	}

	return definition;
}

static bool remote_placement_add(long placement_type, long type, long new_count)
{
	remote_object_add command;

	command.placement_type = placement_type;
	command.object_type = type;
	command.new_count = new_count;

	return remote_command_send(_remote_command_add_object, &command, 0, NULL);
}

static bool remote_placement_modify(long placement_type, long type, long current_count, long datum_index)
{
	bool success = false;
	remote_placement_definition const *definition = remote_placement_definition_get(placement_type);
	tag_block *block;
	tag_block *palette;
	long element_size;

	if (definition != NULL && definition->find_block(type, &block, &palette, &element_size))
	{
		/* a placement begins with the index of its palette entry, an entry with a reference to the tag */
		void const *placement_data = tag_block_get_element_with_size(block, datum_index, element_size);
		remote_object_modify command;

		csmemset(&command, 0, sizeof(command));
		command.placement_type = placement_type;
		command.object_type = type;
		command.current_count = current_count;
		command.datum_index = datum_index;
		command.palette_index = *(short const *)placement_data;
		if (command.palette_index != NONE)
		{
			tag_reference const *reference = (tag_reference const *)tag_block_get_element(palette, command.palette_index);

			strncpy(command.palette_name, reference->name, sizeof(command.palette_name) - 1);
		}

		success = remote_command_send(_remote_command_modify_object, &command, element_size, placement_data);
	}

	return success;
}

static bool remote_placement_delete(long placement_type, long type, long original_count, long datum_index)
{
	remote_object_delete command;

	command.placement_type = placement_type;
	command.object_type = type;
	command.original_count = original_count;
	command.datum_index = datum_index;

	return remote_command_send(_remote_command_delete_object, &command, 0, NULL);
}

bool remote_add_object(long object_type, long new_object_count)
{
	return remote_placement_add(_remote_placement_object, object_type, new_object_count);
}

bool remote_modify_object(long object_type, long current_object_count, long scenario_datum_index, bool force_transmission)
{
	return remote_placement_modify(_remote_placement_object, object_type, current_object_count, scenario_datum_index);
}

bool remote_delete_object(long object_type, long pre_deletion_object_count, long deleted_scenario_datum_index)
{
	return remote_placement_delete(_remote_placement_object, object_type, pre_deletion_object_count, deleted_scenario_datum_index);
}

static bool find_scenario_datum_block(long type, tag_block **block, tag_block **palette, long *element_size)
{
	scenario *scenario = global_scenario_get();

	match_assert(THIS_FILE, 1544, palette);
	match_assert(THIS_FILE, 1545, block);
	match_assert(THIS_FILE, 1546, element_size);

	*block = scenario_get_object_type_scenario_datums(scenario, (short)type, element_size);
	*palette = scenario_get_object_type_scenario_palette(scenario, (short)type);

	return true;
}

static bool apply_object_addition(long type)
{
	scenario *scenario = global_scenario_get();
	tag_block *block = scenario_get_object_type_scenario_datums(scenario, (short)type, NULL);

	tag_block_add_element(block);

	return true;
}

static bool apply_object_modification(long type, long datum_index, void const *placement_data)
{
	scenario *scenario = global_scenario_get();
	long element_size = NONE;
	tag_block *block = scenario_get_object_type_scenario_datums(scenario, (short)type, &element_size);

	void *scenario_object = tag_block_get_element_with_size(block, datum_index, element_size);

	csmemcpy(scenario_object, placement_data, element_size);

	return true;
}

static bool apply_object_update(long type, long datum_index)
{
	object_placement_synchronize_in_game((short)type, datum_index);

	return true;
}

static bool apply_object_deletion(long type, long datum_index)
{
	scenario *scenario = global_scenario_get();
	tag_block *block = scenario_get_object_type_scenario_datums(scenario, (short)type, NULL);
	s_scenario_object *scenario_object = (s_scenario_object *)tag_block_get_element(block, datum_index);

	scenario_object->header.palette_entry_index = NONE;
	object_placement_synchronize_in_game((short)type, datum_index);
	tag_block_delete_element(block, datum_index);

	return true;
}

bool remote_add_light(long original_light_count)
{
	return remote_placement_add(_remote_placement_light, 0, original_light_count);
}

bool remote_modify_light(long current_light_count, long scenario_light_index, bool force_transmission)
{
	bool success = false;
	s_scenario_light const *light = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->lights, scenario_light_index, s_scenario_light);

	if (force_transmission ||
		scenario_light_index != remote_command_globals.last_light_modify_index ||
		csmemcmp(light, &remote_command_globals.last_light_modify_state, sizeof(*light)) != 0)
	{
		success = remote_placement_modify(_remote_placement_light, 0, current_light_count, scenario_light_index);
		remote_command_globals.last_light_modify_index = scenario_light_index;
		remote_command_globals.last_light_modify_time = system_milliseconds();
		remote_command_globals.last_light_modify_state = *light;
	}

	return success;
}

bool remote_delete_light(long original_light_count, long scenario_light_index)
{
	return remote_placement_delete(_remote_placement_light, 0, original_light_count, scenario_light_index);
}

static bool find_light_block(long type, tag_block **block, tag_block **palette, long *element_size)
{
	scenario *scenario = global_scenario_get();

	match_assert(THIS_FILE, 1702, palette);
	match_assert(THIS_FILE, 1703, block);
	match_assert(THIS_FILE, 1704, element_size);

	*palette = &scenario->lights_palette;
	*block = &scenario->lights;
	*element_size = sizeof(s_scenario_light);

	return true;
}

static bool apply_light_addition(long type)
{
	tag_block_add_element(&global_scenario_get()->lights);

	return true;
}

static bool apply_light_modification(long type, long scenario_light_index, void const *placement_data)
{
	scenario *scenario = global_scenario_get();
	s_scenario_light *light = TAG_BLOCK_GET_ELEMENT(&scenario->lights, scenario_light_index, s_scenario_light);

	match_assert(THIS_FILE, 1732, placement_data);

	csmemcpy(light, placement_data, sizeof(*light));

	return true;
}

static bool apply_light_update(long type, long scenario_light_index)
{
	return light_update_from_scenario(scenario_light_index);
}

static bool apply_light_deletion(long type, long scenario_light_index)
{
	scenario *scenario = global_scenario_get();

	match_assert(THIS_FILE, 1754, (scenario_light_index >= 0) && (scenario_light_index < scenario->lights.count));

	light_deleted_from_scenario(scenario_light_index);
	tag_block_delete_element(&scenario->lights, scenario_light_index);

	return true;
}

bool remote_sound_command(long sound_command, void *command_data, long command_length)
{
	remote_sound_command_data command;

	command.sound_command = sound_command;

	return remote_command_send(_remote_command_sound_command, &command, command_length, command_data);
}

bool remote_hs_expression_send(char const *expression)
{
	remote_hs_expression command;

	csmemset(&command, 0, sizeof(command));
	strncpy(command.expression, expression, sizeof(command.expression) - 1);

	return remote_command_send(_remote_command_hs_expression, &command, 0, NULL);
}

bool remote_tag_placement(unsigned long group_tag, char const *tag_path)
{
	remote_tag_placement_data command;

	csmemset(&command, 0, sizeof(command));
	command.group_tag = group_tag;
	strncpy(command.tag_path, tag_path, sizeof(command.tag_path) - 1);

	return remote_command_send(_remote_command_tag_placement, &command, 0, NULL);
}

#else

/* ---------- public code */

void remote_command_initialize(void)
{
}

void remote_command_dispose(void)
{
}

bool remote_command_connect(char const *client_name)
{
	return false;
}

bool remote_command_send(long command_type, void const *command_structure, long payload_size, void const *payload)
{
	return false;
}

void remote_command_process(void)
{
}

bool remote_scenario_update(void)
{
	return false;
}

bool remote_camera_update(long user_index, observer_result const *result)
{
	return false;
}

void remote_camera_force_update(void)
{
}

bool remote_add_object(long object_type, long new_object_count)
{
	return false;
}

bool remote_modify_object(long object_type, long current_object_count, long scenario_datum_index, bool force_transmission)
{
	return false;
}

bool remote_delete_object(long object_type, long pre_deletion_object_count, long deleted_scenario_datum_index)
{
	return false;
}

bool remote_add_light(long original_light_count)
{
	return false;
}

bool remote_modify_light(long current_light_count, long scenario_light_index, bool force_transmission)
{
	return false;
}

bool remote_delete_light(long original_light_count, long scenario_light_index)
{
	return false;
}

bool remote_sound_command(long sound_command, void *command_data, long command_length)
{
	return false;
}

bool remote_hs_expression_send(char const *expression)
{
	return false;
}

bool remote_tag_placement(unsigned long group_tag, char const *tag_path)
{
	return false;
}

#endif // TAG_BUILD
