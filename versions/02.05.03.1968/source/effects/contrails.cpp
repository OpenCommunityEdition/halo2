/* ---------- headers */

#include "cseries/cseries.h"
#include "effects/contrails.h"

/* ---------- globals */

s_data_array *contrail_point_data = NULL;
s_data_array *contrail_data = NULL;

/* ---------- public code */

void contrails_dispose(void)
{
	if (contrail_point_data)
	{
		contrail_point_data = NULL;
	}

	if (contrail_data)
	{
		contrail_data = NULL;
	}
}

void contrails_initialize_for_new_map(void)
{
	data_make_valid(contrail_data);
	data_make_valid(contrail_point_data);
}

void contrails_dispose_from_old_map(void)
{
	data_make_invalid(contrail_point_data);
	data_make_invalid(contrail_data);
}

void contrails_dispose_from_old_structure_bsp(void)
{
}
