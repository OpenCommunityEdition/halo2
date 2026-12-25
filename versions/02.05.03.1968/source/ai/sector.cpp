/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/sector.h"

/* ---------- code */

bool pathfinding_data_all_valid(long scenario_index)
{
	return pathfinding_data_valid(scenario_index, NONE);
}

bool pathfinding_data_valid(long scenario_index, short test_structure_index);
