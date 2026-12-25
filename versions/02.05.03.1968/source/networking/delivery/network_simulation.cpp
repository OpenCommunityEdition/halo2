/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/delivery/network_simulation.h"

/* ---------- public code */

bool c_network_simulation_queue::empty() const
{
	return m_packets.empty();
}
