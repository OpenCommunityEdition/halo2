/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/delivery/network_link.h"

/* ---------- public code */

bool c_network_link::packet_has_voice(
	long packet_mode) const
{
	return packet_mode != _network_packet_mode_out_of_band;
}

char const *c_network_link::get_packet_mode_string(
	long packet_mode)
{
	char const *mode_string = "<unknown>";

	switch (packet_mode)
	{
	case _network_packet_mode_channel:
		mode_string = "channel";
		break;
	case _network_packet_mode_loopback_client:
		mode_string = "loopback-client";
		break;
	case _network_packet_mode_loopback_server:
		mode_string = "loopback-server";
		break;
	case _network_packet_mode_out_of_band:
		mode_string = "out-of-band";
		break;
	}

	return mode_string;
}
