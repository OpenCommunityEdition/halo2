/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/messages/network_message_gateway.h"
#include "networking/messages/network_message_handler.h"

/* ---------- public code */

void c_network_message_gateway::attach_handler(
	c_network_message_handler *message_handler)
{
	m_message_handler = message_handler;
}

void c_network_message_gateway::destroy_gateway()
{
	if (m_initialized)
	{
		if (m_link != NULL)
		{
			m_link->attach_out_of_band(NULL);
			m_link = NULL;
		}
		m_message_handler = NULL;
		m_message_types = NULL;
		m_initialized = false;
	}
}
