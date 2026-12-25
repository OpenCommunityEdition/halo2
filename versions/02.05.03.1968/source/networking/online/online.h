#ifndef __ONLINE_H__
#define __ONLINE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/transport/transport_security.h"

/* ---------- types */

struct s_file_time
{
	dword low_date_time;
	dword high_date_time;
};

#pragma pack(push, 4)
struct s_xuid
{
	unsigned __int64 userid;
	unsigned long user_flags;
};
#pragma pack(pop)

#endif // __ONLINE_H__
