#ifndef __ONLINE_TASK_XBOX_H__
#define __ONLINE_TASK_XBOX_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/online/online_nat.h"
#include "networking/online/online_task.h"
#include "networking/online/online_xbox.h"

/* ---------- forward declarations */

struct _XONLINE_USER;
struct s_xuid;
enum string_id;

/* ---------- constants */

enum
{
	k_number_of_online_services = 14
};

/* ---------- types */

struct s_online_service
{
	dword service_id;
	dword required;
	bool granted;
};

/* ---------- prototypes */

void online_task_dispose(long task_index);
inline s_xuid const *online_user_get_xuid(_XONLINE_USER const *user);
inline bool online_user_is_valid(_XONLINE_USER const *user);
void online_begin_title_update(void);
void online_initialize(void);
void online_dispose(void);
void online_update(void);
long online_get_new_task(void);
void online_stop_all_tasks(void);
s_online_task *online_task_get(long task_index);
e_online_task_status online_task_get_status(long task_index);
char *online_task_type_to_string(e_online_task_type task_type);
void online_task_recycle(long generic_task_index);

/* ---------- globals */

extern s_online_service online_services_used_by_title[k_number_of_online_services];

/* ---------- inline functions */

inline s_xuid const *online_user_get_xuid(_XONLINE_USER const *user)
{
	s_xuid const *result = NULL;

	if (user != NULL)
	{
		result = &user->xuid;
	}

	return result;
}

inline bool online_user_is_valid(_XONLINE_USER const *user)
{
	bool valid = false;

	if (user != NULL && user->xuid.userid != 0)
	{
		valid = true;
	}

	return valid;
}

#endif // __ONLINE_TASK_XBOX_H__
