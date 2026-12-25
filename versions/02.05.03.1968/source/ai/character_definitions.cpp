/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actors.h"
#include "ai/character_definitions.h"
#include "items/weapons.h"
#include "objects/objects.h"

/* ---------- public code */

character_weapon_properties *actor_weapon_properties_get(long actor_index)
{
	character_weapon_properties *result = NULL;
	long weapon_index = actor_get_weapon(actor_index);

	if (weapon_index != NONE)
	{
		weapon_datum *weapon = (weapon_datum *)object_get_and_verify_type(weapon_index, _object_mask_weapon);
		long weapon_definition_index = weapon->definition_index;
		result = character_weapon_properties_get(actor_index, weapon_definition_index);
	}

	return result;
}

character_weapon_properties *character_weapon_properties_get(
	long actor_index,
	long weapon_definition_index);
