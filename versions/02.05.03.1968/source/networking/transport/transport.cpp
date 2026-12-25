/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "cseries/debug_memory.h"
#include "networking/transport/transport.h"
#include "networking/transport/transport_endpoint_set_winsock.h"
#include "networking/transport/transport_private.h"
#include "networking/transport/transport_security.h"
#include "networking/transport/winsockx.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\networking\\transport\\transport.cpp"

/* ---------- types */

struct XONLINE_STARTUP_PARAMS
{
	dword dwReserved;
};

/* ---------- prototypes */

extern "C"
{
	long __stdcall XOnlineStartup(XONLINE_STARTUP_PARAMS const *pxosp);
	long __stdcall XOnlineCleanup(void);
}

/* ---------- globals */

static bool transport_initialized;

/* ---------- code */

void transport_initialize(void)
{
	bool success = true;
	WSAData info = { 0 };
	long status;

	if (success)
	{
		XNetStartupParams xnsp = { 0 };
		xnsp.cfgSizeOfStruct = sizeof(XNetStartupParams);
		xnsp.cfgFlags = 0;
		xnsp.cfgFlags |= XNET_STARTUP_BYPASS_SECURITY;
		xnsp.cfgPrivatePoolSizeInPages = 12;
		xnsp.cfgEnetReceiveQueueLength = 8;
		xnsp.cfgIpFragMaxSimultaneous = 4;
		xnsp.cfgIpFragMaxPacketDiv4 = 8;
		xnsp.cfgSockMaxSockets = 24;
		xnsp.cfgSockDefaultRecvBufsizeInK = 8;
		xnsp.cfgSockDefaultSendBufsizeInK = 8;
		xnsp.cfgKeyRegMax = 4;
		xnsp.cfgSecRegMax = 24;

		status = XNetGetEthernetLinkStatus();
		if ((status & XNET_ETHERNET_LINK_ACTIVE) == 0 || (status & XNET_ETHERNET_LINK_FULL_DUPLEX) == 0)
		{
			error(
				_error_log,
				"ethernet link is %s%s%s%s%s",
				(status & XNET_ETHERNET_LINK_ACTIVE) ? "connected" : "not connected",
				(status & XNET_ETHERNET_LINK_100MBPS) ? " at 100 Mbps" : "",
				(status & XNET_ETHERNET_LINK_10MBPS) ? " at 10 Mbps" : "",
				(status & XNET_ETHERNET_LINK_FULL_DUPLEX) ? " in full-duplex mode" : "",
				(status & XNET_ETHERNET_LINK_HALF_DUPLEX) ? " in half-duplex mode" : "");
		}

		DEBUG_XBOX_MEMORY_CONSUMER("XNetStartup", 72);
		status = XNetStartup(&xnsp);
		xbox_memory_consumer_end();

		if (status != 0)
		{
			error(_error_silent, "XNetStartup() failed");
			success = false;
		}
	}

	if (success)
	{
		DEBUG_XBOX_MEMORY_CONSUMER("WSAStartup", 87);
		status = WSAStartup(0x0002, &info);
		xbox_memory_consumer_end();

		if (status != 0)
		{
			error(_error_silent, "WSAStartup() failed; error= %s", winsock_error_to_string(status));
			success = false;
		}
	}

	if (success)
	{
		XONLINE_STARTUP_PARAMS xosp = { 0 };
		DEBUG_XBOX_MEMORY_CONSUMER("XOnlineStartup", 106);
		status = XOnlineStartup(&xosp);
		xbox_memory_consumer_end();

		if (status != 0)
		{
			error(_error_silent, "XOnlineStartup() failed\n");
			success = false;
		}
	}

	transport_initialized = success;
	success = success && transport_security_initialize();

	if (!success)
	{
		error(_error_silent, "### ERROR transport_initialize() failed!");
	}
}

void transport_dispose(void)
{
	transport_security_dispose();
	XOnlineCleanup();
	WSACleanup();
	XNetCleanup();
	transport_initialized = false;
}

bool transport_network_available(void)
{
	bool available = transport_initialized;
	available &= (XNetGetEthernetLinkStatus() & XNET_ETHERNET_LINK_ACTIVE) != 0;
	return available;
}

void transport_global_update(void)
{
	if (transport_secure_address_pending())
	{
		transport_secure_address_resolve();
	}
}

long transport_get_packet_overhead(long transport_type)
{
	long overhead = 0;
	switch (transport_type)
	{
	case _transport_type_udp:
		overhead = XBOX_PACKET_HEADER_SIZE + XBOX_PACKET_UDP_OVERHEAD_SIZE + XBOX_PACKET_TRAILER_SIZE;
		break;

	case _transport_type_vdp:
		overhead = XBOX_PACKET_HEADER_SIZE + XBOX_PACKET_VDP_OVERHEAD_SIZE + XBOX_PACKET_TRAILER_SIZE;
		break;

	case _transport_type_tcp:
		overhead = XBOX_PACKET_HEADER_SIZE + XBOX_PACKET_TCP_OVERHEAD_SIZE + XBOX_PACKET_TRAILER_SIZE;
		break;
	}
	return overhead;
}

long transport_get_packet_maximum_payload(long transport_type)
{
	long maximum_payload = XBOX_MAXIMUM_PAYLOAD_SIZE;
	return maximum_payload;
}
