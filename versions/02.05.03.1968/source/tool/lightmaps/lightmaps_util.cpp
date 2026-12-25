/* ---------- headers */

#include "tool/lightmaps/lightmaps_util.h"

#include "cseries/cseries_errors.h"
#include "math/random_math.h"
#include "scenario/scenario.h"
#include "structures/structure_bsp_definitions.h"

/* ---------- constants */

#define THIS_FILE "lightmaps\\lightmaps_util.cpp"

/* ---------- code */

real real_random_stratified(long stratum_index, long stratum_count)
{
	return (real_random() + stratum_index) / stratum_count;
}
