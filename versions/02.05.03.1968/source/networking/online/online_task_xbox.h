#ifndef __ONLINE_TASK_XBOX_H__
#define __ONLINE_TASK_XBOX_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/online/online_task.h"
#include "networking/online/online_xbox.h"

/* ---------- forward declarations */

struct _XONLINE_USER;
struct s_xuid;
enum string_id;

/* ---------- prototypes */

void online_initialize(void);
void online_dispose(void);
void online_update(void);
void online_begin_title_update(void);
e_online_task_status online_task_get_status(long task_index);
void online_task_dispose(long task_index);
long online_get_new_task(void);
void online_task_recycle(long generic_task_index);
char *online_task_type_to_string(e_online_task_type task_type);
s_online_task *online_task_get(long task_index);
void online_stop_all_tasks(void);

#endif // __ONLINE_TASK_XBOX_H__
