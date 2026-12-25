/* ---------- headers */

#include "cseries/cseries.h"
#include "game/players.h"

/* ---------- constants */

enum
{
	MAXIMUM_ACTIVE_NAV_POINTS = 4
};

enum
{
	_nav_point_flag = 0,
	_nav_point_object,
	NUMBER_OF_NAV_POINT_TYPES
};

/* ---------- types */

struct hud_nav_point_datum
{
	short nav_index;
	short type : 4;
	short screen_type : 4;
	real z_offset;
	long reference_index;
};

struct hud_nav_point_player_datum
{
	hud_nav_point_datum nav_points[MAXIMUM_ACTIVE_NAV_POINTS];
};

/* ---------- prototypes */

void hud_activate_nav_point(short nav_index, long player_index, short type, long reference_index, real vertical_offset); // static, not matched yet
void hud_activate_team_nav_point(short nav_index, short team_index, short type, long reference_index, real vertical_offset); // static, not matched yet
void hud_deactivate_nav_point(long player_index, short type, long reference_index); // static, not matched yet
void hud_deactivate_team_nav_point(short team_index, short type, long reference_index); // static, not matched yet

/* ---------- globals */

static hud_nav_point_player_datum *nav_point_data;

/* ---------- code */

void hud_initialize_nav_points_for_new_map(
	void)
{
	csmemset(nav_point_data, NONE, k_number_of_users * sizeof(hud_nav_point_player_datum));

	return;
}

void hud_dispose_nav_points_from_old_map(
	void)
{
	return;
}

void hud_dispose_nav_points(
	void)
{
	return;
}

void hud_activate_nav_point_with_flag(
	short nav_index,
	long player_index,
	short flag_index,
	real vertical_offset)
{
	hud_activate_nav_point(nav_index, player_index, _nav_point_flag, flag_index, vertical_offset);

	return;
}

void hud_activate_nav_point_with_object(
	short nav_index,
	long player_index,
	long object_index,
	real vertical_offset)
{
	hud_activate_nav_point(nav_index, player_index, _nav_point_object, object_index, vertical_offset);

	return;
}

void hud_activate_team_nav_point_with_flag(
	short nav_index,
	short team_index,
	short flag_index,
	real vertical_offset)
{
	hud_activate_team_nav_point(nav_index, team_index, _nav_point_flag, flag_index, vertical_offset);

	return;
}

void hud_activate_team_nav_point_with_object(
	short nav_index,
	short team_index,
	long object_index,
	real vertical_offset)
{
	hud_activate_team_nav_point(nav_index, team_index, _nav_point_object, object_index, vertical_offset);

	return;
}

void hud_deactivate_nav_point_with_flag(
	long player_index,
	short flag_index)
{
	hud_deactivate_nav_point(player_index, _nav_point_flag, flag_index);

	return;
}

void hud_deactivate_nav_point_with_object(
	long player_index,
	long object_index)
{
	hud_deactivate_nav_point(player_index, _nav_point_object, object_index);

	return;
}

void hud_deactivate_team_nav_point_with_flag(
	short team_index,
	short flag_index)
{
	hud_deactivate_team_nav_point(team_index, _nav_point_flag, flag_index);

	return;
}

void hud_deactivate_team_nav_point_with_object(
	short team_index,
	long object_index)
{
	hud_deactivate_team_nav_point(team_index, _nav_point_object, object_index);

	return;
}

void hud_unit_activate_nav_point_with_flag(
	short nav_index,
	long unit_index,
	short flag_index,
	real vertical_offset)
{
	long player_index = player_index_from_unit_index(unit_index);

	if (player_index != NONE)
	{
		hud_activate_nav_point_with_flag(nav_index, player_index, flag_index, vertical_offset);
	}

	return;
}

void hud_unit_activate_nav_point_with_object(
	short nav_index,
	long unit_index,
	long object_index,
	real vertical_offset)
{
	long player_index = player_index_from_unit_index(unit_index);

	if (player_index != NONE)
	{
		hud_activate_nav_point_with_object(nav_index, player_index, object_index, vertical_offset);
	}

	return;
}

void hud_unit_deactivate_nav_point_with_flag(
	long unit_index,
	short flag_index)
{
	long player_index = player_index_from_unit_index(unit_index);

	if (player_index != NONE)
	{
		hud_deactivate_nav_point_with_flag(player_index, flag_index);
	}

	return;
}

void hud_unit_deactivate_nav_point_with_object(
	long unit_index,
	long object_index)
{
	long player_index = player_index_from_unit_index(unit_index);

	if (player_index != NONE)
	{
		hud_deactivate_nav_point_with_object(player_index, object_index);
	}

	return;
}
