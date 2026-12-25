/* ---------- headers */

#include "cseries/cseries.h"
#include "devices/devices.h"
#include "memory/data.h"

/* ---------- prototypes */

void create_initial_device_groups(void); // static, not matched yet

/* ---------- globals */

s_data_array *device_groups_data;

/* ---------- code */

void devices_initialize_for_new_map(void)
{
	data_make_valid(device_groups_data);
	create_initial_device_groups();
}

void devices_dispose_from_old_map(void)
{
	data_make_invalid(device_groups_data);
}
