/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmap_group.h"
#include "cseries/cseries_errors.h"
#include "effects/effect_definitions.h"
#include "effects/material_effect_definitions.h"
#include "items/item_definitions.h"
#include "objects/damage_effect_definitions.h"
#include "objects/object_definitions.h"
#include "sound/sound_definitions.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum
{
	k_maximum_predicted_bitmaps_per_item = 8
};

/* ---------- prototypes */

static bool item_postprocess(long tag_index, bool for_editing);

/* ---------- tag definitions */

TAG_FLAGS(item_flags, k_item_definition_flags_count)
{
	"always maintains z up",
	"destroyed by explosions",
	"unaffected by gravity"
};

TAG_BLOCK(predicted_bitmaps_block, k_maximum_predicted_bitmaps_per_item, sizeof(struct tag_reference), NULL, NULL, NULL)
{
	{ _field_tag_reference, "bitmap", &global_bitmap_reference },
	FIELD_TERMINATOR
};

TAG_GROUP(item, ITEM_DEFINITION_TAG, 2, sizeof(struct _item_definition), FLAG(_tag_group_is_game_critical_bit) | FLAG(_tag_group_can_be_reloaded_bit), OBJECT_DEFINITION_TAG, item_postprocess)
{
	FIELD_EXPLANATION("$$$ ITEM $$$", ""),
	{ _field_long_flags, "flags", &item_flags },
	{ _field_short_integer, "OLD message index" },
	{ _field_short_integer, "sort order" },
	{ _field_real, "multiplayer on-ground scale" },
	{ _field_real, "campaign on-ground scale" },
	FIELD_EXPLANATION("NEW hud messages", "everything you need to display shite"),
	{ _field_string_id, "pickup message" },
	{ _field_string_id, "swap message" },
	{ _field_string_id, "pickup or dual msg" },
	{ _field_string_id, "swap or dual msg" },
	{ _field_string_id, "dual-only msg" },
	{ _field_string_id, "picked up msg" },
	{ _field_string_id, "singluar quantity msg" },
	{ _field_string_id, "plural quantity msg" },
	{ _field_string_id, "switch-to msg" },
	{ _field_string_id, "switch-to from ai msg" },
	FIELD_USELESS_PAD(148),
	{ _field_tag_reference, "UNUSED*", &global_material_effects_reference },
	{ _field_tag_reference, "collision sound", &global_sound_reference },
	{ _field_block, "predicted bitmaps", &predicted_bitmaps_block },
	FIELD_USELESS_PAD(92),
	{ _field_tag_reference, "detonation damage effect", &global_damage_reference },
	{ _field_real_bounds, "detonation delay:seconds" },
	{ _field_tag_reference, "detonating effect", &global_effect_reference },
	{ _field_tag_reference, "detonation effect", &global_effect_reference },
	FIELD_TERMINATOR
};

/* ---------- private code */

/* The material effects of an item were once a field of the item itself, now every object has them. */
static bool item_postprocess(long tag_index, bool for_editing)
{
	item_definition *item = item_definition_get(tag_index);

	if (item->item.unused.name_length && item->object.material_effects.name_length)
	{
		error(_error_category_objects, _error_delayed, "material effect tag references were set in both spots for item tag %s", tag_get_name(tag_index));
	}

	if (item->item.unused.name_length && !item->object.material_effects.name_length)
	{
		tag_reference_set(&item->object.material_effects, MATERIAL_EFFECTS_DEFINITION_TAG, item->item.unused.name);
		item->object.material_effects.index = item->item.unused.index;
	}

	tag_reference_set(&item->item.unused, MATERIAL_EFFECTS_DEFINITION_TAG, "");

	return true;
}
