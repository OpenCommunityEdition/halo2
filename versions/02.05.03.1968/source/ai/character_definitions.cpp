/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actors.h"
#include "ai/character_definitions.h"
#include "ai/styles.h"
#include "cache/cache_files.h"
#include "items/weapons.h"
#include "objects/objects.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "units/units.h"

/* ---------- public code */

character_general_properties *character_definition_general_properties_get(long character_definition_index)
{
	character_general_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->general.count > 0)
		{
			result = TAG_BLOCK_GET_ELEMENT(&character_definition->general, 0, character_general_properties);
			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

character_vitality_properties *character_definition_vitality_properties_get(long character_definition_index)
{
	character_vitality_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->vitality.count > 0)
		{
			result = TAG_BLOCK_GET_ELEMENT(&character_definition->vitality, 0, character_vitality_properties);
			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

character_perception_properties *character_definition_perception_properties_get(long character_definition_index)
{
	character_perception_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->perception.count > 0)
		{
			result = TAG_BLOCK_GET_ELEMENT(&character_definition->perception, 0, character_perception_properties);
			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

character_movement_properties *character_definition_movement_properties_get(long character_definition_index)
{
	character_movement_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->movement.count > 0)
		{
			result = TAG_BLOCK_GET_ELEMENT(&character_definition->movement, 0, character_movement_properties);
			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

character_engage_properties *character_definition_engage_properties_get(long actor_index, long character_definition_index)
{
	character_engage_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		short attitude = 0;
		style_definition *style = actor_get_style(actor_index);

		if (style)
		{
			attitude = style->attitude;
		}

		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->engage.count > 0)
		{
			if (attitude < character_definition->engage.count)
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->engage, attitude, character_engage_properties);
			}
			else
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->engage, 0, character_engage_properties);
			}

			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

character_evasion_properties *character_definition_evasion_properties_get(long actor_index, long character_definition_index)
{
	character_evasion_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		short attitude = 0;
		style_definition *style = actor_get_style(actor_index);

		if (style)
		{
			attitude = style->attitude;
		}

		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->evasion.count > 0)
		{
			if (attitude < character_definition->evasion.count)
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->evasion, attitude, character_evasion_properties);
			}
			else
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->evasion, 0, character_evasion_properties);
			}

			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

character_cover_properties *character_definition_cover_properties_get(long actor_index, long character_definition_index)
{
	character_cover_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		short attitude = 0;
		style_definition *style = actor_get_style(actor_index);

		if (style)
		{
			attitude = style->attitude;
		}

		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->cover.count > 0)
		{
			if (attitude < character_definition->cover.count)
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->cover, attitude, character_cover_properties);
			}
			else
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->cover, 0, character_cover_properties);
			}

			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

character_search_properties *character_definition_search_properties_get(long actor_index, long character_definition_index)
{
	character_search_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		short attitude = 0;
		style_definition *style = actor_get_style(actor_index);

		if (style)
		{
			attitude = style->attitude;
		}

		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->search.count > 0)
		{
			if (attitude < character_definition->search.count)
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->search, attitude, character_search_properties);
			}
			else
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->search, 0, character_search_properties);
			}

			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

character_presearch_properties *character_definition_presearch_properties_get(long actor_index, long character_definition_index)
{
	character_presearch_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		short attitude = 0;
		style_definition *style = actor_get_style(actor_index);

		if (style)
		{
			attitude = style->attitude;
		}

		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->presearch.count > 0)
		{
			if (attitude < character_definition->presearch.count)
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->presearch, attitude, character_presearch_properties);
			}
			else
			{
				result = TAG_BLOCK_GET_ELEMENT(&character_definition->presearch, 0, character_presearch_properties);
			}

			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

character_look_properties *character_definition_look_properties_get(long character_definition_index)
{
	character_look_properties *result = NULL;

	while (character_definition_index != NONE)
	{
		struct character_definition *character_definition = character_definition_get(character_definition_index);

		if (character_definition->look.count > 0)
		{
			result = TAG_BLOCK_GET_ELEMENT(&character_definition->look, 0, character_look_properties);
			break;
		}

		character_definition_index = character_definition->parent_reference.index;
	}

	return result;
}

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

character_weapon_properties *character_weapon_properties_get(long actor_index, long weapon_definition_index)
{
	character_weapon_properties *result = NULL;
	actor_datum *actor = actor_get(actor_index);
	long character_definition_index = actor->meta.character_definition_index;
	struct character_definition *character_definition = NULL;

	while (character_definition_index != NONE)
	{
		character_definition = character_definition_get(character_definition_index);

		for (short index = 0; index < character_definition->weapon.count; index++)
		{
			character_weapon_properties *weapon_properties = TAG_BLOCK_GET_ELEMENT(&character_definition->weapon, index, character_weapon_properties);

			if (weapon_properties->weapon.index == weapon_definition_index)
			{
				result = weapon_properties;
				goto done;
			}
		}

		character_definition_index = character_definition->parent_reference.index;
	}

done:
	return result;
}

character_grenade_properties *actor_grenade_properties_get(long actor_index)
{
	character_grenade_properties *result = NULL;
	actor_datum *actor = actor_get(actor_index);

	short grenade_type = unit_get_current_grenade_type(actor->meta.unit_index);

	if (grenade_type != NONE)
	{
		result = character_grenade_properties_get(actor->meta.character_definition_index, grenade_type);
	}

	return result;
}

character_grenade_properties *character_grenade_properties_get(long character_definition_index, short type)
{
	character_grenade_properties *result = NULL;
	struct character_definition *character_definition = NULL;

	while (character_definition_index != NONE)
	{
		character_definition = character_definition_get(character_definition_index);

		for (short grenade_block_index = 0; grenade_block_index < character_definition->grenades.count; grenade_block_index++)
		{
			character_grenade_properties *grenade_properties = TAG_BLOCK_GET_ELEMENT(&character_definition->grenades, grenade_block_index, character_grenade_properties);

			if (grenade_properties->grenade_type == type)
			{
				result = grenade_properties;
				goto done;
			}
		}

		character_definition_index = character_definition->parent_reference.index;
	}

done:
	return result;
}
