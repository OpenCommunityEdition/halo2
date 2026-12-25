/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/sort.h"

/* ---------- types */

template<typename t_type>
class templated_sort
{
public:
	void qsort(t_type *base, unsigned long num, bool (*compare)(t_type, t_type, void const *), void const *compare_data);
	void shortsort(t_type *lo, t_type *hi, bool (*compare)(t_type, t_type, void const *), void const *compare_data);
};

/* ---------- code */

void qsort_4byte(void *base, unsigned int num, sort_4byte_compare_function compare, void const *compare_data)
{
	templated_sort<long> sort;

	sort.qsort((long *)base, num, compare, compare_data);
}

void qsort_2byte(void *base, unsigned int num, sort_2byte_compare_function compare, void const *compare_data)
{
	templated_sort<short> sort;

	sort.qsort((short *)base, num, compare, compare_data);
}

long bsearch_4byte(long key_val, long const *base, long count, bsearch_4byte_compare_function compare, void const *compare_data)
{
	long const key = key_val;
	long const *base_ptr = base;
	long const *ptr;
	long limit;
	long cmp_val;

	for (limit = count; limit != 0; limit >>= 1)
	{
		ptr = base_ptr + (limit >> 1);
		cmp_val = compare(key, *ptr, compare_data);
		if (cmp_val == 0)
		{
			return ptr - base;
		}
		if (cmp_val > 0)
		{
			base_ptr = ptr + 1;
			limit--;
		}
	}

	return NONE;
}

long bsearch_elements(void const *key_val, void const *base, long count, long element_size, bsearch_elements_compare_function compare, void const *compare_data)
{
	char const *base_ptr = (char const *)base;
	char const *ptr;
	long limit;
	long cmp_val;

	for (limit = count; limit != 0; limit >>= 1)
	{
		ptr = base_ptr + (limit >> 1) * element_size;
		cmp_val = compare(key_val, ptr, compare_data);
		if (cmp_val == 0)
		{
			return (ptr - (char const *)base) / element_size;
		}
		if (cmp_val > 0)
		{
			base_ptr = ptr + element_size;
			limit--;
		}
	}

	return NONE;
}
