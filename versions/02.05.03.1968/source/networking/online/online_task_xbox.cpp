/* ---------- headers */

#include <xtl.h>
#include "cseries/cseries.h"
#include "memory/data.h"
#include "networking/online/online_task.h"
#include "networking/online/online_task_xbox.h"

/* ---------- globals */

static s_data_array *g_task_data = NULL;

/* ---------- code */

s_online_task *online_task_get(long task_index)
{
	return DATUM_GET(g_task_data, task_index, s_online_task);
}
