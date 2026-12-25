/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/ring_buffer.h"

/* ---------- public code */

long c_ring_buffer::size() const
{
	return ring_size;
}

bool c_ring_buffer::empty() const
{
	return count() == 0;
}

bool c_ring_buffer::full() const
{
	return count() == ring_size;
}

long c_ring_buffer::first_element() const
{
	return empty() ? NONE : head_index;
}

long c_ring_buffer::next_element(long element_index) const
{
	long next_element_index = NONE;

	if (element_index != NONE)
	{
		long element_position = (element_index - head_index + ring_size) % ring_size;

		if (element_position >= 0 && element_position < element_count - 1)
		{
			next_element_index = (element_index + 1) % ring_size;
		}
	}

	return next_element_index;
}

void c_ring_buffer::clear()
{
	head_index = 0;
	element_count = 0;
}

long c_ring_buffer::remove_element()
{
	long out_index = NONE;

	if (!empty())
	{
		out_index = head_index;
		head_index = (head_index + 1) % ring_size;
		element_count--;
	}

	return out_index;
}
