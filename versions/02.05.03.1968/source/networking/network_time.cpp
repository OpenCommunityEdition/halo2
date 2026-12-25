/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/network_time.h"

/* ---------- public code */

unsigned long network_time_get(
	void);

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
