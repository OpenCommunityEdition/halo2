/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/delivery/network_link.h"
#include "networking/logic/network_logic.h"
#include "networking/messages/network_message_gateway.h"
#include "networking/transport/transport_security.h"

/* ---------- types */

struct s_network_broadcast_search_globals
{
	bool initialized;
	c_network_link *link;
	c_network_message_gateway *message_gateway;
	bool search_active;
	bool sessions_updated;
	unsigned long last_broadcast_message_sent;
	s_transport_secure_nonce search_nonce;
	long maximum_session_count;
	s_available_session *session_storage;
};

/* ---------- globals */

static s_network_broadcast_search_globals g_broadcast_search_globals;

/* ---------- public code */

void network_broadcast_search_dispose()
{
	csmemset(&g_broadcast_search_globals, 0, sizeof(g_broadcast_search_globals));
}
