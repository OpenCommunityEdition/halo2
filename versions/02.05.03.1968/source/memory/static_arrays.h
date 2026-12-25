#ifndef __STATIC_ARRAYS_H__
#define __STATIC_ARRAYS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/integer_math.h"
#include "text/unicode.h"

#include <stdarg.h>
#include <string.h>

/* ---------- constants */

#define STATIC_ARRAYS_H "..\\..\\source\\memory\\static_arrays.h"

/* ---------- types */

template<typename t_type, typename t_storage_type, long k_minimum_value, long k_maximum_value_plus_one>
class c_enum
{
public:
	c_enum &operator=(t_type value)
	{
		m_value = (t_storage_type)value;

		return *this;
	}

	operator t_type() const
	{
		return (t_type)m_value;
	}

	bool operator==(t_type value) const
	{
		return value == (t_type)m_value;
	}

	bool in_range() const
	{
		return m_value >= k_minimum_value && m_value < k_maximum_value_plus_one;
	}

	void set_raw_value(t_storage_type value)
	{
		m_value = value;
	}

private:
	t_storage_type m_value;
};

template<typename t_type, typename t_storage_type, long k_maximum_count>
class c_flags_no_init
{
public:
	void clear()
	{
		m_flags = 0;
	}

	void set_all()
	{
		/* an original bug: this sets one bit too many, and valid() is false after it */
		m_flags = MASK(k_maximum_count + 1);
	}

	bool valid_bit(t_type bit) const
	{
		bool result = bit >= 0 && bit < k_maximum_count;

		return result;
	}

	bool test(t_type bit) const
	{
		match_assert(STATIC_ARRAYS_H, 585, valid_bit(bit));

		bool result = TEST_FLAG(m_flags, bit);

		return result;
	}

	bool test_range(t_type start_bit, t_type end_bit) const
	{
		match_assert(STATIC_ARRAYS_H, 596, valid_bit(start_bit) && valid_bit(end_bit) && (start_bit <= end_bit));

		unsigned long mask = MASK(end_bit + 1 - start_bit) << start_bit;
		bool result = TEST_MASK(m_flags, mask);

		return result;
	}

	void set(t_type bit, bool value)
	{
		match_assert(STATIC_ARRAYS_H, 608, valid_bit(bit));

		if (value)
		{
			m_flags |= FLAG(bit);
		}
		else
		{
			m_flags &= ~FLAG(bit);
		}
	}

	void toggle(t_type bit)
	{
		match_assert(STATIC_ARRAYS_H, 626, valid_bit(bit));

		m_flags ^= FLAG(bit);
	}

	bool valid() const
	{
		bool result = (m_flags >> k_maximum_count) == 0;

		return result;
	}

	bool operator==(c_flags_no_init const &other) const
	{
		return m_flags == other.m_flags;
	}

	t_storage_type get_unsafe() const
	{
		return m_flags;
	}

	void set_unsafe(t_storage_type flags)
	{
		m_flags = flags;

		match_assert(STATIC_ARRAYS_H, 685, valid());
	}

private:
	t_storage_type m_flags;
};

template<typename t_type, typename t_storage_type, long k_maximum_count>
class c_flags : public c_flags_no_init<t_type, t_storage_type, k_maximum_count>
{
public:
	c_flags()
	{
		clear();
	}
};

template<long k_maximum_count>
class c_static_flags
{
public:
	c_static_flags()
	{
	}

	c_static_flags(long count, byte value)
	{
		fill(count, value);
	}

	void fill(long count, byte value)
	{
		match_assert(STATIC_ARRAYS_H, 714, count>=0 && count<=k_maximum_count);

		csmemset(m_flags, value, BIT_VECTOR_SIZE_IN_LONGS(count) * sizeof(unsigned long));
	}

	void clear()
	{
		csmemset(m_flags, 0, sizeof(m_flags));
	}

	void clear_range(long count)
	{
		match_assert(STATIC_ARRAYS_H, 831, (count >= 0) && (count <= k_maximum_count));

		csmemset(m_flags, 0, BIT_VECTOR_SIZE_IN_LONGS(count) * sizeof(unsigned long));
	}

	void set_all()
	{
		csmemset(m_flags, -1, sizeof(m_flags));
	}

	void set_range(long count)
	{
		match_assert(STATIC_ARRAYS_H, 820, (count >= 0) && (count <= k_maximum_count));

		csmemset(m_flags, -1, BIT_VECTOR_SIZE_IN_LONGS(count) * sizeof(unsigned long));
	}

	void and_range(c_static_flags const *vector_a, c_static_flags const *vector_b, long count)
	{
		unsigned long const *bits_a = vector_a->get_bits_direct();
		unsigned long const *bits_b = vector_b->get_bits_direct();

		match_assert(STATIC_ARRAYS_H, 787, (count >= 0) && (count <= k_maximum_count));

		for (long long_index = 0; long_index < BIT_VECTOR_SIZE_IN_LONGS(count); long_index++)
		{
			m_flags[long_index] = bits_a[long_index] & bits_b[long_index];
		}
	}

	void copy(c_static_flags const *source)
	{
		csmemcpy(m_flags, source->m_flags, sizeof(m_flags));
	}

	void and(c_static_flags const *vector_a)
	{
		match_assert(STATIC_ARRAYS_H, 851, vector_a);

		long word_count = BIT_VECTOR_SIZE_IN_LONGS(k_maximum_count);
		for (long i = 0; i < word_count; i++)
		{
			m_flags[i] = m_flags[i] & vector_a->m_flags[i];
		}
	}

	void invert_bits()
	{
		long word_count = BIT_VECTOR_SIZE_IN_LONGS(k_maximum_count);
		for (long i = 0; i < word_count; i++)
		{
			m_flags[i] = ~m_flags[i];
		}

		/* an original bug: this should be k_maximum_count, so too many bits of the last long are cleared */
		long remaining_bits = word_count & (LONG_BITS - 1);
		unsigned long mask = 0xffffffff;
		if (remaining_bits > 0)
		{
			mask >>= LONG_BITS - remaining_bits;
		}

		m_flags[word_count - 1] = m_flags[word_count - 1] & mask;
	}

	void keep_range(long count)
	{
		match_assert(STATIC_ARRAYS_H, 900, count>=0 && count<=k_maximum_count);

		long final_word = BIT_VECTOR_SIZE_IN_LONGS(count) - 1;
		long word_count = BIT_VECTOR_SIZE_IN_LONGS(k_maximum_count);
		for (long i = final_word + 1; i < word_count; i++)
		{
			m_flags[i] = 0;
		}

		long remaining_bits = count & (LONG_BITS - 1);
		unsigned long mask = 0xffffffff;
		if (remaining_bits > 0)
		{
			mask >>= LONG_BITS - remaining_bits;
		}

		m_flags[final_word] = m_flags[final_word] & mask;
	}

	bool is_clear() const
	{
		bool result = true;
		long word_count = BIT_VECTOR_SIZE_IN_LONGS(k_maximum_count);
		for (long i = 0; i < word_count; i++)
		{
			result = result & (m_flags[i] == 0);
		}

		return result;
	}

	void set(long index, bool value)
	{
		match_assert(STATIC_ARRAYS_H, 725, index>=0 && index<k_maximum_count);

		BIT_VECTOR_SET_FLAG(m_flags, index, value);
	}

	bool test(long index) const;

	unsigned long const *get_bits_direct() const
	{
		return m_flags;
	}

	void set_bits_direct_destructive(long count, unsigned long const *bits)
	{
		match_assert(STATIC_ARRAYS_H, 757, IN_RANGE(count, 0, k_maximum_count));

		csmemcpy(m_flags, bits, BIT_VECTOR_SIZE_IN_LONGS(count) * sizeof(unsigned long));
	}

	long highest_bit_set_in_range(long count) const
	{
		match_assert(STATIC_ARRAYS_H, 972, count>=0 && count<=k_maximum_count);

		return bit_vector_highest_bit_set(m_flags, count);
	}

	long count_bits_set() const
	{
		return bit_vector_count_bits(m_flags, k_maximum_count);
	}

	unsigned long *get_writable_bits_direct()
	{
		return m_flags;
	}

	static long const MAX_COUNT = k_maximum_count;

private:
	unsigned long m_flags[BIT_VECTOR_SIZE_IN_LONGS(k_maximum_count)];
};

/* Not marked inline: some callers of the original call it. */
template<long k_maximum_count>
bool c_static_flags<k_maximum_count>::test(long index) const
{
	match_assert(STATIC_ARRAYS_H, 733, index>=0 && index<k_maximum_count);

	return BIT_VECTOR_TEST_FLAG(m_flags, index);
}

#endif // __STATIC_ARRAYS_H__
