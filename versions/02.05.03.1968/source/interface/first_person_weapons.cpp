/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/first_person_weapons.h"
#include "models/render_models.h"
#include "render/render.h"
#include "tag_files/string_ids.h"

/* ---------- code */

void first_person_weapons_dispose(void)
{
}

long first_person_weapon_get_user_index(long weapon_index);

short first_person_weapon_get_markers_by_string_id_render(
	long weapon_index,
	string_id name,
	object_marker *markers,
	short maximum_marker_count)
{
	long user_index = first_person_weapon_get_user_index(weapon_index);
	if (render.user_index == user_index)
	{
		return first_person_weapon_get_markers_by_string_id(weapon_index, name, markers, maximum_marker_count);
	}
	return 0;
}

short first_person_weapon_get_markers_by_string_id(
	long weapon_index,
	string_id name,
	object_marker *markers,
	short maximum_marker_count);
