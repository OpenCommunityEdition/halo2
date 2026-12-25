/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/messages/network_message_queue.h"

/* ---------- constants */

enum
{
	k_network_message_queue_maximum_fragment_size_bytes = 32,
	k_network_message_queue_maximum_fragment_size_bits = 256,
	k_network_message_queue_minimum_bits = 2,
	k_network_message_queue_sequence_number_bits = 10,
	k_network_message_queue_sequence_number_compressed_bits = 4,
};

/* ---------- public code */

long c_network_message_queue::space_required_bits(long packet_size_bits, long packet_remaining_bits)
{
	return k_network_message_queue_minimum_bits;
}
