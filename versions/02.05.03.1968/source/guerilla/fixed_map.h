#ifndef __FIXED_MAP_H__
#define __FIXED_MAP_H__
#pragma once

/* ---------- headers */

#include <algorithm>
#include <functional>

/* ---------- types */

/* compares elements by their member `key`, with each other and with a key */
template<typename t_type, typename t_key, typename t_compare>
class member_compare_t
{
public:
	bool operator()(const t_type& a, const t_type& b) const
	{
		return t_compare()(a.key, b.key);
	}

	bool operator()(const t_type& a, const t_key& b) const
	{
		return t_compare()(a.key, b);
	}

	bool operator()(const t_key& a, const t_type& b) const
	{
		return t_compare()(a, b.key);
	}
};

/* a map over a static array, which ends with an element that has the key `end_key` */
template<typename t_key, typename t_value, typename t_compare = std::less<t_key> >
class fixed_map
{
public:
	struct value_type
	{
		t_key key;
		t_value value;
	};

	typedef member_compare_t<value_type, t_key, t_compare> value_compare;

	fixed_map(value_type* elements, const t_value& default_value, const t_key& end_key) :
		m_default_value(default_value),
		m_end_key(end_key),
		m_begin(elements),
		m_end(elements)
	{
		while (m_end->key != m_end_key)
		{
			++m_end;
		}

		std::sort(m_begin, m_end, value_compare());
	}

	const t_value& operator[](const t_key& key) const
	{
		value_type* element = std::lower_bound(m_begin, m_end, key, value_compare());

		return element == m_end || t_compare()(key, element->key) ? m_default_value : element->value;
	}

private:
	t_value m_default_value;
	t_key m_end_key;
	value_type* m_begin;
	value_type* m_end;
};

#endif // __FIXED_MAP_H__
