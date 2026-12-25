/* ---------- headers */

#include "cseries/cseries.h"
#include "game/game_time.h"
#include "hs/hs.h"
#include "hs/hs_library_internal.h"
#include "hs/hs_runtime.h"
#include "hs/object_lists.h"
#include "memory/data.h"
#include "objects/objects.h"

/* ---------- macros */

#define hs_thread_get(thread_index) (DATUM_GET(hs_thread_data, (thread_index), hs_thread))

/* ---------- types */

struct s_hs_runtime_globals
{
	bool initialized;
	bool require_gc;
	long executing_thread_index;
};

/* ---------- prototypes */

long hs_syntax_nth(long expression_index, short n);
void hs_thread_main(long thread_index); // static, not matched yet
static void hs_stack_pop(long thread_index);
static void hs_wake(long thread_index);
long *hs_arguments_evaluate(long thread_index, short formal_parameter_count, short const *formal_parameters, bool initialize); // static, not matched yet
long hs_find_thread_by_script(short script_index);
long hs_find_thread_by_name(char const *name); // static, not matched yet
long hs_long_to_boolean(long n);
long hs_string_to_boolean(long n);
long hs_short_to_real(long s);
long hs_enum_to_real(long e);
long hs_object_name_to_object_list(long object_name_index);
long hs_object_to_object_list(long object_index);

/* ---------- globals */

s_data_array *hs_global_data = NULL;
s_data_array *hs_thread_data = NULL;
static s_hs_runtime_globals hs_runtime_globals = { 0 };

/* ---------- code */

long hs_syntax_nth(long expression_index, short n) // static, but nothing calls it yet
{
	while (n-- > 0)
	{
		expression_index = hs_syntax_get(expression_index)->next_node_index;
	}

	return expression_index;
}

void hs_runtime_reset_time(long previous_time)
{
	if (hs_runtime_globals.initialized)
	{
		long thread_index;
		long delta = game_time_get() - previous_time;

		for (thread_index = data_next_index(hs_thread_data, NONE);
			hs_runtime_globals.initialized && thread_index != NONE;
			thread_index = data_next_index(hs_thread_data, thread_index))
		{
			hs_thread *thread = hs_thread_get(thread_index);

			if (thread->sleep_until >= 0)
			{
				thread->sleep_until = thread->sleep_until + delta < 0 ? 0 : thread->sleep_until + delta;
			}

			if (TEST_BIT(thread->flags, _hs_thread_latent_sleep_bit) && thread->latent_sleep_until >= 0)
			{
				thread->latent_sleep_until = thread->latent_sleep_until + delta < 0 ? 0 : thread->latent_sleep_until + delta;
			}
		}
	}
}

void hs_runtime_dispose(void)
{
	data_make_invalid(hs_global_data);
}

short hs_runtime_command_script_evaluate(long thread_index)
{
	short result = _hs_command_script_running;
	hs_thread *thread = hs_thread_get(thread_index);

	if (thread->sleep_until == HS_SLEEP_COMMAND_SCRIPT_ATOM)
	{
		thread->sleep_until = 0;
	}

	if (thread->sleep_until >= 0 && thread->sleep_until <= game_time_get())
	{
		hs_thread_main(thread_index);

		if (thread->sleep_until == HS_SLEEP_FINISHED)
		{
			result = _hs_command_script_finished;
		}
		else if (thread->sleep_until == HS_SLEEP_COMMAND_SCRIPT_ATOM)
		{
			result = _hs_command_script_atom;
		}
		else
		{
			result = _hs_command_script_running;
		}
	}

	return result;
}

bool hs_wake_by_name(char const *script_name)
{
	long thread_index = hs_find_thread_by_name(script_name);
	bool success = false;

	if (thread_index != NONE)
	{
		hs_wake(thread_index);
		success = true;
	}

	return success;
}

static void hs_stack_pop(long thread_index)
{
	hs_thread *thread = hs_thread_get(thread_index);

	thread->stack = thread->stack->parent;
}

static void hs_wake(long thread_index)
{
	hs_thread *thread = hs_thread_get(thread_index);

	if (thread->sleep_until == HS_SLEEP_FINISHED)
	{
	}
	else
	{
		thread->sleep_until = 0;

		if (TEST_BIT(thread->flags, _hs_thread_latent_sleep_bit))
		{
			thread->sleep_until = thread->latent_sleep_until;
			SET_BIT(thread->flags, _hs_thread_latent_sleep_bit, false);
		}
		else if (thread->stack->expression_index != NONE
			&& hs_syntax_get(thread->stack->expression_index)->function_index == _hs_function_sleep_until)
		{
			hs_stack_pop(thread_index);
		}
		else if (thread->stack->parent
			&& thread->stack->parent->expression_index != NONE
			&& hs_syntax_get(thread->stack->parent->expression_index)->function_index == _hs_function_sleep_until)
		{
			hs_stack_pop(thread_index);
			hs_stack_pop(thread_index);
			SET_BIT(thread->flags, _hs_thread_in_function_call_bit, false);
		}
	}
}

long hs_find_thread_by_script(short script_index) // static, but nothing calls it yet
{
	long thread_index;

	for (thread_index = data_next_index(hs_thread_data, NONE);
		thread_index != NONE;
		thread_index = data_next_index(hs_thread_data, thread_index))
	{
		hs_thread *thread = hs_thread_get(thread_index);

		if (thread->script_index == script_index)
		{
			return thread_index;
		}
	}

	return NONE;
}

long hs_long_to_boolean(long n) // static, but nothing calls it yet
{
	long result;

	*(bool *)&result = !n;
	return result;
}

long hs_string_to_boolean(long n) // static, but nothing calls it yet
{
	return hs_long_to_boolean(strlen((char const *)n));
}

long hs_short_to_real(long s) // static, but nothing calls it yet
{
	long result;

	*(real *)&result = (real)(short)s;
	return result;
}

long hs_enum_to_real(long e) // static, but nothing calls it yet
{
	long result;

	*(real *)&result = (real)((short)e + 1);
	return result;
}

long hs_object_name_to_object_list(long object_name_index) // static, but nothing calls it yet
{
	long object_list_index = NONE;
	long object_index = object_index_from_name_index((short)object_name_index);

	if (object_index != NONE)
	{
		object_list_index = object_list_new();
		object_list_add(object_list_index, object_index);
	}

	return object_list_index;
}

long hs_object_to_object_list(long object_index) // static, but nothing calls it yet
{
	long object_list_index = NONE;

	if (object_index != NONE)
	{
		object_list_index = object_list_new();
		object_list_add(object_list_index, object_index);
	}

	return object_list_index;
}

long *hs_macro_function_evaluate(short function_index, long thread_index, bool initialize)
{
	hs_function_definition const *function_definition = hs_function_get(function_index);

	return hs_arguments_evaluate(thread_index, function_definition->formal_parameter_count, function_definition->formal_parameters, initialize);
}
