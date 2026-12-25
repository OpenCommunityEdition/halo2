/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "tag_files/tag_groups.h"
#include "units/unit_definitions.h"

/* ---------- public code */

long unit_definition_get_active_hud_index(unit_definition const *unit_definition, bool in_multiplayer)
{
	long result = NONE;
	short hud_index = in_multiplayer ? _unit_hud_multiplayer : _unit_hud_default;

	hud_index = (short)MIN(hud_index, unit_definition->unit.huds.count - 1);
	result = hud_index < 0 ? NONE : TAG_BLOCK_GET_ELEMENT(&unit_definition->unit.huds, hud_index, unit_hud_reference)->hud.index;

	return result;
}

long unit_definition_get_seat_active_hud_index(unit_definition const *unit_definition, short seat_index, bool in_multiplayer)
{
	unit_seat const *seat = TAG_BLOCK_GET_ELEMENT(&unit_definition->unit.seats, seat_index, unit_seat);
	long result = NONE;
	short hud_index = in_multiplayer ? _unit_hud_multiplayer : _unit_hud_default;

	hud_index = (short)MIN(hud_index, seat->seat_huds.count - 1);
	result = hud_index < 0 ? NONE : TAG_BLOCK_GET_ELEMENT(&seat->seat_huds, hud_index, unit_hud_reference)->hud.index;

	return result;
}
