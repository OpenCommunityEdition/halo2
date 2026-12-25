#ifndef __FULL_ITERATOR_H__
#define __FULL_ITERATOR_H__
#pragma once

/* ---------- types */

/* visits all elements of a standard container: for (full_iterator<container> iter(elements); iter; ++iter) */
template<typename t_container>
struct full_iterator
{
	typedef typename t_container::iterator iterator;
	typedef typename t_container::reference reference;

	full_iterator(t_container &container) :
		current(container.begin()),
		container(container),
		last(container.end())
	{
	}

	operator void const *() const
	{
		return current == last ? NULL : this;
	}

	full_iterator &operator++()
	{
		++current;

		return *this;
	}

	reference operator*() const
	{
		return *current;
	}

	iterator operator->() const
	{
		return current;
	}

	iterator current;
	t_container &container;
	iterator last;
};

#endif // __FULL_ITERATOR_H__
