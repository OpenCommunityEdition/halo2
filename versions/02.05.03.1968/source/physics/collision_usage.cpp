/* ---------- headers */

#include "cseries/cseries.h"
#include "physics/collision_usage.h"
#include <stdlib.h>

/* ---------- constants */

enum
{
	k_collision_period_total = NUMBER_OF_COLLISION_TIME_PERIODS,
	MAXIMUM_COLLISION_PERIOD_STACK_DEPTH = 8,
	MAXIMUM_COLLISION_USERS_TO_RENDER = 6
};

/* ---------- types */

struct collision_log
{
	long calls;
	__int64 elapsed_time;
};

struct collision_function
{
	collision_log total_all_users;
	collision_log usage_by_user[NUMBER_OF_COLLISION_USER_TYPES];
};

struct collision_period
{
	bool reset_upon_next_use;
	bool valid;
	long period_count;
	collision_function function[NUMBER_OF_COLLISION_FUNCTION_TYPES];
};

struct collision_overall_usage
{
	short user_type;
	word pad;
	collision_log total_all_periods;
	collision_log usage_by_period[NUMBER_OF_COLLISION_TIME_PERIODS];
};

/* ---------- prototypes */

short collision_log_get_current_period(void);
int __cdecl collision_log_compare_users(void const *p1, void const *p2);

/* ---------- globals */

short global_collision_period_depth = 0;
short global_collision_periods[MAXIMUM_COLLISION_PERIOD_STACK_DEPTH];

/* ---------- code */

void collision_log_dispose(void)
{
}

short collision_log_get_current_period(void) // static, but nothing calls it yet
{
	short collision_period = NONE;

	if (global_collision_period_depth > 0)
	{
		collision_period = global_collision_periods[global_collision_period_depth - 1];
	}

	return collision_period;
}

int __cdecl collision_log_compare_users(void const *p1, void const *p2) // static, but nothing calls it yet
{
	collision_overall_usage const *c1 = (collision_overall_usage const *)p1;
	collision_overall_usage const *c2 = (collision_overall_usage const *)p2;

	if (c1->total_all_periods.calls > c2->total_all_periods.calls)
	{
		return -1;
	}
	else if (c1->total_all_periods.calls < c2->total_all_periods.calls)
	{
		return 1;
	}

	return 0;
}
