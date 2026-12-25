/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/sliding_window.h"

/* ---------- public code */

bool c_sliding_window::initialized() const
{
	return m_initialized;
}

bool c_sliding_window::full() const
{
	return current_size() >= m_size;
}

bool c_sliding_window::empty() const
{
	return current_size() == 0;
}

void c_sliding_window::reset(bool initialize, long initial_sequence_number)
{
	m_leading_sequence_number = initial_sequence_number;
	m_trailing_sequence_number = initial_sequence_number;
	m_window.clear();
	m_initialized = initialize;
}
