/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/network_globals.h"
#include "networking/network_time.h"
#include "objects/objects.h"

/* ---------- types */

struct object_datum;

/* ---------- prototypes */

void network_test();
void network_test_bitstream(); // static, not matched yet
void network_test_delete_closed_channels(); // static, not matched yet
void network_test_peer_updates(); // static, not matched yet

/* ---------- globals */

long g_network_test_rate = 5;
unsigned long g_network_test_last_timestamp = 0;
s_network_globals network_globals = { 0 };
bool g_network_test = false;

/* ---------- code */

bool network_initialized()
{
	return network_globals.initialized;
}

void network_test_ping();

void network_test() // static, but nothing calls it yet
{
	if (g_network_test)
	{
		unsigned long period_msec = g_network_test_rate == 0 ? 0 : 1000 / g_network_test_rate;
		if ((unsigned long)network_time_since(g_network_test_last_timestamp) >= period_msec)
		{
			if (false)
			{
				network_test_bitstream();
			}
			if (false)
			{
				network_test_ping();
			}
			if (true)
			{
				network_test_peer_updates();
			}
			network_test_delete_closed_channels();
			g_network_test_last_timestamp = network_time_get();
		}
	}
}
