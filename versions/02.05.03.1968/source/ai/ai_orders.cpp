/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/ai_orders.h"
#include "ai/ai_script.h"
#include "ai/squads.h"
#include "cseries/cseries_errors.h"
#include "game/game_time.h"
#include "game/players.h"
#include "hs/hs.h"
#include "hs/hs_runtime.h"
#include "hs/hs_scenario_definitions.h"
#include "memory/data.h"
#include "saved_games/game_state.h"
#include "scenario/scenario.h"
#include "tag_files/tag_groups.h"

#include <string.h>

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\ai\\ai_orders.cpp"

enum
{
	MAXIMUM_TRIGGERS = 128
};

enum
{
	_condition_inverted_bit = 0
};

enum
{
	_condition_a_or_greater_alive = 0,
	_condition_a_or_fewer_alive,
	_condition_x_or_greater_strength,
	_condition_x_or_less_strength,
	_condition_if_enemy_sighted,
	_condition_after_a_ticks,
	_condition_alerted_by_squad,
	_condition_script_ref_true,
	_condition_script_ref_false,
	_condition_trigger_volume_any_true,
	_condition_trigger_volume_all_true,
	k_condition_type_count
};

/* ---------- types */

struct order_completion_condition_definition
{
	short rule_type;
	short squad_index;
	short squad_group_index;
	short a;
	byte unknown08[0x10];
	real x;
	byte unknown1C[0x8];
	short trigger_volume_index;
	byte unknown26[0xA];
	char exit_condition_script[32];
	short exit_condition_script_index;
	byte unknown52[0x26];
	dword flags;
};

/* ---------- prototypes */

bool orders_complete(order_ending_definition *ending, long squad_index, long squad_group_index);
bool squad_condition_satisfied(order_completion_condition_definition *condition, long squad_index);
bool group_condition_satisfied(order_completion_condition_definition *condition, long squad_group_index);
bool players_in_trigger_volume(short trigger_volume_index, bool all);

/* ---------- globals */

long *g_trigger_activations;

/* ---------- code */

void orders_initialize(void)
{
	g_trigger_activations = (long *)game_state_malloc("orders activations", NULL, sizeof(long) * BIT_VECTOR_SIZE_IN_LONGS(MAXIMUM_TRIGGERS));
}

void orders_initialize_for_new_map(void)
{
	csmemset(g_trigger_activations, 0, sizeof(long) * BIT_VECTOR_SIZE_IN_LONGS(MAXIMUM_TRIGGERS));
}

short order_next_order(long squad_index, long squad_group_index, short order_index)
{
	orders_definition *orders = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_orders, order_index, orders_definition);
	long next = NONE;

	for (short ending_index = 0; ending_index < orders->order_endings.count; ending_index++)
	{
		order_ending_definition *ending = TAG_BLOCK_GET_ELEMENT(&orders->order_endings, ending_index, order_ending_definition);

		if (orders_complete(ending, squad_index, squad_group_index))
		{
			next = ending->next_order_index;
		}
	}

	return (short)next;
}

bool orders_complete(order_ending_definition *ending, long squad_index, long squad_group_index)
{
	short satisfied = 0;
	short required = 1;

	match_assert(THIS_FILE, 507, (squad_index == NONE) || (squad_group_index == NONE));

	if (ending->combination_rule == _trigger_combination_rule_or)
	{
		required = 1;
	}
	else
	{
		required = (short)ending->triggers.count;
	}

	for (short i = 0; i < ending->triggers.count; i++)
	{
		order_trigger_reference *trigger_ref = TAG_BLOCK_GET_ELEMENT(&ending->triggers, i, order_trigger_reference);
		bool triggered = trigger_test(trigger_ref->trigger_index, squad_index, squad_group_index);

		if (triggered != TEST_BIT(trigger_ref->flags, _order_trigger_reference_inverted_bit))
		{
			satisfied++;
			if (satisfied >= required)
			{
				break;
			}
		}
	}

	return satisfied >= required;
}

bool trigger_test(short trigger_index, long squad_index, long squad_group_index)
{
	bool result = false;
	trigger_definition *trigger = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_triggers, trigger_index, trigger_definition);

	if (TEST_FLAG(trigger->flags, _trigger_latch_bit) && BIT_VECTOR_TEST_FLAG(g_trigger_activations, trigger_index))
	{
		result = true;
	}
	else
	{
		short satisfied = 0;
		short needed;

		if (trigger->combination_rule == _trigger_combination_rule_or)
		{
			needed = 1;
		}
		else
		{
			needed = (short)trigger->conditions.count;
		}

		for (short i = 0; i < trigger->conditions.count; i++)
		{
			order_completion_condition_definition *condition = TAG_BLOCK_GET_ELEMENT(&trigger->conditions, i, order_completion_condition_definition);

			if ((squad_group_index != NONE && group_condition_satisfied(condition, squad_group_index))
				|| (squad_index != NONE && squad_condition_satisfied(condition, squad_index)))
			{
				satisfied++;
				if (satisfied >= needed)
				{
					break;
				}
			}
		}

		if (satisfied >= needed)
		{
			result = true;
			if (TEST_FLAG(trigger->flags, _trigger_latch_bit))
			{
				BIT_VECTOR_SET_FLAG(g_trigger_activations, trigger_index, true);
			}
		}
	}

	return result;
}

bool squad_condition_satisfied(order_completion_condition_definition *condition, long squad_index)
{
	bool result;
	hs_script *script_entry;
	long script_result;

	if (condition->squad_index != NONE)
	{
		squad_index = condition->squad_index;
	}
	else if (condition->squad_group_index != NONE)
	{
		return group_condition_satisfied(condition, NONE);
	}

	squad_datum *squad = DATUM_GET(squad_data, squad_index, squad_datum);

	switch (condition->rule_type)
	{
	case _condition_a_or_greater_alive:
		result = squad->current_count >= condition->a;
		break;
	case _condition_a_or_fewer_alive:
		result = squad->current_count <= condition->a;
		break;
	case _condition_x_or_greater_strength:
		result = squad->current_strength_fraction >= condition->x;
		break;
	case _condition_x_or_less_strength:
		result = squad->current_strength_fraction <= condition->x;
		break;
	case _condition_if_enemy_sighted:
		result = squad->enemy_visible;
		break;
	case _condition_after_a_ticks:
		result = game_time_get() > squad->orders_start_time + condition->a;
		break;
	case _condition_alerted_by_squad:
		error(_error_silent, "WARNING! The alerted_by_squad ending condition is NOT IMPLEMENTED!");
		break;
	case _condition_script_ref_true:
		if (condition->exit_condition_script_index != NONE)
		{
			script_entry = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->hs_scripts, condition->exit_condition_script_index, hs_script);
			global_script_context.current_squad_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(squad_index);
			script_result = hs_runtime_internal_evaluate(script_entry->root_expression_index);
			result = *(bool *)&script_result;
		}
		else
		{
			result = false;
		}
		break;
	case _condition_script_ref_false:
		if (condition->exit_condition_script_index != NONE)
		{
			script_entry = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->hs_scripts, condition->exit_condition_script_index, hs_script);
			global_script_context.current_squad_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(squad_index);
			script_result = hs_runtime_internal_evaluate(script_entry->root_expression_index);
			result = !(*(bool *)&script_result);
		}
		else
		{
			result = false;
		}
		break;
	case _condition_trigger_volume_any_true:
		result = players_in_trigger_volume(condition->trigger_volume_index, false);
		break;
	case _condition_trigger_volume_all_true:
		result = players_in_trigger_volume(condition->trigger_volume_index, true);
		break;
	default:
		result = false;
		break;
	}

	if (TEST_FLAG(condition->flags, _condition_inverted_bit))
	{
		result = !result;
	}

	return result;
}

bool group_condition_satisfied(order_completion_condition_definition *condition, long squad_group_index)
{
	bool result;
	hs_script *script_entry;
	long script_result;

	if (condition->squad_index != NONE)
	{
		return squad_condition_satisfied(condition, NONE);
	}
	else if (condition->squad_group_index != NONE)
	{
		squad_group_index = condition->squad_group_index;
	}

	squad_group_datum *group = DATUM_GET(squad_group_data, squad_group_index, squad_group_datum);

	switch (condition->rule_type)
	{
	case _condition_a_or_greater_alive:
		result = group->current_count >= condition->a;
		break;
	case _condition_a_or_fewer_alive:
		result = group->current_count <= condition->a;
		break;
	case _condition_x_or_greater_strength:
		result = group->current_strength_fraction >= condition->x;
		break;
	case _condition_x_or_less_strength:
		result = group->current_strength_fraction <= condition->x;
		break;
	case _condition_if_enemy_sighted:
		result = group->enemy_visible;
		break;
	case _condition_after_a_ticks:
		result = game_time_get() > group->orders_start_time + condition->a;
		break;
	case _condition_alerted_by_squad:
		error(_error_silent, "WARNING! The alerted_by_squad ending condition is NOT IMPLEMENTED!");
		match_vassert(THIS_FILE, 698, FALSE, "FALSE");
		break;
	case _condition_script_ref_true:
		if (condition->exit_condition_script_index != NONE)
		{
			script_entry = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->hs_scripts, condition->exit_condition_script_index, hs_script);
			global_script_context.current_squad_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(squad_group_index) | (_ai_index_squad_group << 30);
			script_result = hs_runtime_internal_evaluate(script_entry->root_expression_index);
			result = *(bool *)&script_result;
		}
		else
		{
			result = false;
		}
		break;
	case _condition_script_ref_false:
		if (condition->exit_condition_script_index != NONE)
		{
			script_entry = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->hs_scripts, condition->exit_condition_script_index, hs_script);
			global_script_context.current_squad_index = DATUM_INDEX_TO_ABSOLUTE_INDEX(squad_group_index) | (_ai_index_squad_group << 30);
			script_result = hs_runtime_internal_evaluate(script_entry->root_expression_index);
			result = !(*(bool *)&script_result);
		}
		else
		{
			result = false;
		}
		break;
	case _condition_trigger_volume_any_true:
		result = players_in_trigger_volume(condition->trigger_volume_index, false);
		break;
	case _condition_trigger_volume_all_true:
		result = players_in_trigger_volume(condition->trigger_volume_index, true);
		break;
	default:
		result = false;
		break;
	}

	if (TEST_FLAG(condition->flags, _condition_inverted_bit))
	{
		result = !result;
	}

	return result;
}

bool players_in_trigger_volume(short trigger_volume_index, bool all)
{
	bool result = false;
	c_data_iterator<player_datum> iterator;

	iterator.begin(player_data);
	while (iterator.next())
	{
		player_datum *player = iterator.get_datum();
		bool in_volume = scenario_trigger_volume_test_object(trigger_volume_index, player->unit_index);

		if (all)
		{
			result &= in_volume;
		}
		else if (in_volume)
		{
			result = in_volume;
			break;
		}
	}

	return result;
}

void run_entry_script(long ai_index, short order_index)
{
	orders_definition *orders = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_orders, order_index, orders_definition);

	if (orders->enter_script_index != NONE)
	{
		global_script_context.current_squad_index = ai_index;
		hs_script *script_entry = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->hs_scripts, orders->enter_script_index, hs_script);
		hs_runtime_evaluate(script_entry->root_expression_index, false);
	}
}

bool orders_verify_script_references(orders_definition *orders)
{
	bool result = true;

	orders->enter_script_index = NONE;
	if (strlen(orders->script_name) > 0)
	{
		orders->enter_script_index = hs_find_script_by_name(orders->script_name);
		if (orders->enter_script_index == NONE)
		{
			error(_error_silent, "AI ERROR: Entry script %s not found for orders %s", orders->script_name, orders->name);
			result = false;
		}
	}

	return result;
}

bool trigger_verify_script_references(trigger_definition *trigger)
{
	bool result = true;

	for (long i = 0; i < trigger->conditions.count; i++)
	{
		order_completion_condition_definition *condition = TAG_BLOCK_GET_ELEMENT(&trigger->conditions, i, order_completion_condition_definition);

		if (condition->rule_type == _condition_script_ref_true || condition->rule_type == _condition_script_ref_false)
		{
			condition->exit_condition_script_index = hs_find_script_by_name(condition->exit_condition_script);
			if (condition->exit_condition_script_index == NONE)
			{
				error(_error_silent, "AI ERROR: Condition script %s not found for trigger %s", condition->exit_condition_script, trigger->name);
				result = false;
			}
		}
	}

	return result;
}

short orders_get_by_name(char const *name)
{
	short order_index = NONE;
	scenario *scenario = global_scenario_get();

	if (scenario != NULL)
	{
		for (short i = 0; i < scenario->ai_orders.count; i++)
		{
			orders_definition *orders = TAG_BLOCK_GET_ELEMENT(&scenario->ai_orders, i, orders_definition);

			if (_strnicmp(orders->name, name, sizeof(orders->name)) == 0)
			{
				order_index = i;
				break;
			}
		}
	}

	return order_index;
}

bool order_locked(short order_index)
{
	orders_definition *orders = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->ai_orders, order_index, orders_definition);

	return TEST_BIT(orders->flags, _order_locked);
}
