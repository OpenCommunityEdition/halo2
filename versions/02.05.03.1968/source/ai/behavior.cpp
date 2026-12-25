/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/behavior.h"
#include "ai/behavior_structures.h"

/* ---------- prototypes */

#ifdef DEBUG

void behavior_log_reset(void);

#else

#define behavior_log_reset() ((void)0)

#endif

/* ---------- globals */

short current_log_entry;

/* ---------- code */

Behavior_header::Behavior_header(short index, short type, long condition_flags)
{
	this->index = index;
	this->type = type;
	this->condition_flags = condition_flags;
	this->disallowed = -2;
}

Behavior_impulse::Behavior_impulse(short index, long condition_flags, short (*get_impulse)(long, behavior_state *)) :
	Behavior_header(index, _behavior_type_impulse, condition_flags)
{
	this->get_impulse = get_impulse;
}

#ifdef DEBUG

void behavior_log_reset(void)
{
	current_log_entry = 0;
}

#endif
