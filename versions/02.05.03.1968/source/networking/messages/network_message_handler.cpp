/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/messages/network_message_handler.h"
#include "networking/messages/network_messages.h"
#include "networking/network_globals.h"

/* ---------- public code */

void c_network_message_handler::handle_test(
	long channel_index,
	s_network_message_test const *message)
{
	network_test_messages_handle_message(channel_index, message->in_sequence, message->identifier);
}
