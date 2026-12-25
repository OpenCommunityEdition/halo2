/*
NETWORK_TIME.CPP
*/

/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_windows.h"
#include "networking/network_time.h"

/* ---------- globals */

static bool g_network_time_locked;
static unsigned long g_network_time_locked_timestamp;

/* ---------- public code */

void network_time_lock(
	bool locked)
{
	g_network_time_locked = locked;
	g_network_time_locked_timestamp = system_milliseconds();
}

unsigned long network_time_get(
	void)
{
	return g_network_time_locked
		? g_network_time_locked_timestamp
		: system_milliseconds();
}

long network_time_difference_msec(
	unsigned long timestamp1,
	unsigned long timestamp2)
{
	return timestamp2 - timestamp1;
}

long network_time_since(
	unsigned long timestamp)
{
	return network_time_difference_msec(timestamp, network_time_get());
}
