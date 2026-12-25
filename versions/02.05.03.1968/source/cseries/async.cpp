/* ---------- headers */

#include <xtl.h>
#include "cseries/cseries.h"
#include "cseries/async.h"
#include <stdio.h>

/* ---------- code */

bool simple_yield_function(void *flag)
{
	return async_test_completion_flag(flag);
}

void async_yield_until_done_attributed(bool volatile *done, bool idle_sound, e_yield_reason yield_reason)
{
	async_yield_until_done_function((void *)done, simple_yield_function, idle_sound, yield_reason);
}

void async_yield_until_done(bool volatile *done, bool idle_sound)
{
	async_yield_until_done_function((void *)done, simple_yield_function, idle_sound, _yield_for_unknown);
}
