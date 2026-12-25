/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/event_handling.h"

/* ---------- globals */

static short g_cached_pas_cluster_index;

/* ---------- public code */

void event_handling_initialize(void)
{
	g_cached_pas_cluster_index = NONE;
}
