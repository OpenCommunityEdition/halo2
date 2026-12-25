/* ---------- headers */

#include "cseries/cseries.h"
#include "structures/structure_detail_objects.h"
#include "structures/structure_runtime_decals.h"
#include "structures/structures.h"

/* ---------- code */

void structures_initialize(void)
{
	structure_detail_objects_initialize();
	structure_decals_initialize();
}

void structures_initialize_for_new_map(void)
{
	structure_detail_objects_initialize_for_new_map();
	structure_decals_initialize_for_new_map();
}

void structures_dispose_from_old_map(void)
{
	structure_decals_dispose_from_old_map();
	structure_detail_objects_dispose_from_old_map();
}

void structures_dispose(void)
{
	structure_decals_dispose();
	structure_detail_objects_dispose();
}
