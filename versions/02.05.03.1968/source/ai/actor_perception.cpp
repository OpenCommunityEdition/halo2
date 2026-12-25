/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/props.h"
#include <stdlib.h>

/* ---------- types */

struct trackable_prop
{
	long pref_index;
	short salience;
};

/* ---------- prototypes */

short prop_update_salience(prop_ref_datum *pref);
int __cdecl perception_qsort_compare_tracks(void const *p1, void const *p2);

/* ---------- code */

short prop_update_salience(prop_ref_datum *pref)
{
	prop_datum *prop = PROP_GET(pref->prop_index);
	pref->salience = prop->importance;
	return pref->salience;
}

int __cdecl perception_qsort_compare_tracks(void const *p1, void const *p2) // static, but nothing calls it yet
{
	trackable_prop const *tp1 = (trackable_prop const *)p1;
	trackable_prop const *tp2 = (trackable_prop const *)p2;

	if (tp1->salience >= tp2->salience)
	{
		return -1;
	}
	return 1;
}
