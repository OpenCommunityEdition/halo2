/* ---------- headers */

#include "cseries/cseries.h"
#include <stdlib.h>

/* ---------- prototypes */

int __cdecl poll_endpoint_array_compare_proc(void const *a, void const *b);

/* ---------- private code */

int __cdecl poll_endpoint_array_compare_proc(void const *a, void const *b) // static, but nothing calls it yet
{
	a = *(void const *const *)a;
	b = *(void const *const *)b;

	if (a == NULL && b != NULL)
	{
		return 1;
	}
	else if (a != NULL && b == NULL)
	{
		return -1;
	}

	return 0;
}
