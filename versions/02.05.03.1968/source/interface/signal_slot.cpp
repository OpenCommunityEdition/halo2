/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/signal_slot.h"

/* ---------- public code */

_slot::_slot()
{
	m_next = NULL;
	m_previous = NULL;
	m_signal = NULL;
}

_slot::~_slot()
{
	if (m_signal)
	{
		m_signal->disconnect(this);
		m_signal = NULL;
	}
}

_signal::_signal()
{
	initialize();
}

_signal::~_signal()
{
	while (m_first)
	{
		disconnect(m_first);
	}
}

void _signal::disconnect_all()
{
	while (m_first)
	{
		disconnect(m_first);
	}
}
