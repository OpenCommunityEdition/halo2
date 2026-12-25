/* ---------- headers */

#include "cseries/cseries.h"
#include "objects/damage.h"
#include "objects/damage_resistances.h"
#include "tag_files/string_ids.h"

/* ---------- globals */

string_id damage_part_string_id_list[NUMBER_OF_DAMAGE_PARTS] =
{
	_string_id_gut,
	_string_id_chest,
	_string_id_head,
	_string_id_invalid,											/* _damage_part_left_shoulder */
	_string_id_l_arm,
	_string_id_l_leg,
	_string_id_l_foot,
	_string_id_invalid,											/* _damage_part_right_shoulder */
	_string_id_r_arm,
	_string_id_r_leg,
	_string_id_r_foot
};
