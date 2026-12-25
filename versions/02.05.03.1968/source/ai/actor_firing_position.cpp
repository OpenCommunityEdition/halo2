/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/firing_positions.h"

/* ---------- types */

struct pre_evaluator_table_entry
{
	short evaluation_mode_mask;
	void (*evaluation_function)(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions);
};

/* ---------- prototypes */

void pre_evaluator_global(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_cornering(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_uncover(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_pursuit(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_hint_plane(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_panic(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_guard(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_postsearch(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_hide(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_attack(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void pre_evaluator_combatmove(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions); // static, not matched yet
void firing_position_pre_evaluate(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions);

/* ---------- globals */

static pre_evaluator_table_entry const global_pre_evaluator_table[] =
{
	{ -1, pre_evaluator_global },
	{ FLAG(_firing_point_evaluation_mode_fight), pre_evaluator_attack },
	{ FLAG(_firing_point_evaluation_mode_fight) | FLAG(_firing_point_evaluation_mode_cover) | FLAG(_firing_point_evaluation_mode_uncover) | FLAG(_firing_point_evaluation_mode_avoid), pre_evaluator_combatmove },
	{ FLAG(_firing_point_evaluation_mode_fight), pre_evaluator_hint_plane },
	{ FLAG(_firing_point_evaluation_mode_guard), pre_evaluator_guard },
	{ FLAG(_firing_point_evaluation_mode_postsearch), pre_evaluator_postsearch },
	{ FLAG(_firing_point_evaluation_mode_panic) | FLAG(_firing_point_evaluation_mode_vehicle_cover), pre_evaluator_panic },
	{ FLAG(_firing_point_evaluation_mode_pursue), pre_evaluator_pursuit },
	{ FLAG(_firing_point_evaluation_mode_uncover), pre_evaluator_uncover },
	{ FLAG(_firing_point_evaluation_mode_panic) | FLAG(_firing_point_evaluation_mode_cover), pre_evaluator_hide },
	{ FLAG(_firing_point_evaluation_mode_fight) | FLAG(_firing_point_evaluation_mode_cover) | FLAG(_firing_point_evaluation_mode_uncover), pre_evaluator_cornering },
	{ 0, NULL }
};

/* ---------- code */

void firing_position_pre_evaluate(long actor_index, firing_position_evaluation_context *evaluation_context, short firing_position_count, firing_position *firing_positions) // static, but nothing calls it yet
{
	pre_evaluator_table_entry const *evaluator = global_pre_evaluator_table;
	while (evaluator->evaluation_function)
	{
		if (evaluator->evaluation_mode_mask & FLAG(evaluation_context->evaluation_mode))
		{
			evaluator->evaluation_function(actor_index, evaluation_context, firing_position_count, firing_positions);
		}
		evaluator++;
	}
}
