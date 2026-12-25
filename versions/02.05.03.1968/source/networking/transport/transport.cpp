/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/transport/transport.h"
#include "networking/transport/transport_private.h"

/* ---------- code */

long transport_get_packet_maximum_payload(long transport_type)
{
	long maximum_payload = XBOX_MAXIMUM_PAYLOAD_SIZE;
	return maximum_payload;
}
