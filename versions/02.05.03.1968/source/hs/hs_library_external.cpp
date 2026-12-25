/* ---------- headers */

#include "cseries/cseries.h"
#include "hs/hs_library_external.h"
#include "hs/object_lists.h"
#include "interface/terminal.h"
#include "math/color_math.h"
#include "objects/objects.h"
#include "units/units.h"
#include <string.h>

/* ---------- macros */

/* The asserts of this file use it on c_flags. */
#undef TEST_FLAG

/* ---------- prototypes */

bool hs_trigger_volume_test_objects(short trigger_volume_index, long object_list_index, bool and);
void hs_object_iterate_names_containing(char const *name_string, void (*iterator)(short)); // static, not matched yet
void hs_object_orient(long object_index, short flag_index, bool set_position, bool set_facing); // static, not matched yet

/* ---------- code */

bool hs_not(bool value)
{
	return !value;
}

void hs_print(char const *string)
{
	terminal_printf(global_real_argb_green, string);
}

bool hs_trigger_volume_test_objects_all(short trigger_volume_index, long object_list_index)
{
	return hs_trigger_volume_test_objects(trigger_volume_index, object_list_index, true);
}

bool hs_trigger_volume_test_objects_any(short trigger_volume_index, long object_list_index)
{
	return hs_trigger_volume_test_objects(trigger_volume_index, object_list_index, false);
}

bool hs_unit_can_see_object(long unit_index, long object_index, real degrees);

bool hs_objects_can_see_object(long object_list_index, long object_index, real degrees)
{
	long reference_index;
	long unit_index;
	bool visible = false;

	for (unit_index = object_list_get_first(object_list_index, &reference_index);
		unit_index != NONE;
		unit_index = object_list_get_next(object_list_index, &reference_index))
	{
		if (unit_try_and_get(unit_index) && hs_unit_can_see_object(unit_index, object_index, degrees))
		{
			visible = true;
			break;
		}
	}

	return visible;
}

bool hs_unit_can_see_flag(long unit_index, short flag_index, real degrees);

bool hs_objects_can_see_flag(long object_list_index, short flag_index, real degrees)
{
	long reference_index;
	long unit_index;
	bool visible = false;

	for (unit_index = object_list_get_first(object_list_index, &reference_index);
		unit_index != NONE;
		unit_index = object_list_get_next(object_list_index, &reference_index))
	{
		if (unit_try_and_get(unit_index) && hs_unit_can_see_flag(unit_index, flag_index, degrees))
		{
			visible = true;
			break;
		}
	}

	return visible;
}

void hs_object_create(short object_name_index)
{
	if (object_name_index != NONE)
	{
		object_new_by_name(object_name_index, false);
	}
}

void hs_object_create_clone(short object_name_index)
{
	if (object_name_index != NONE)
	{
		object_new_by_name(object_name_index, true);
	}
}

void hs_object_create_anew(short object_name_index)
{
	if (object_name_index != NONE)
	{
		long old_object_index = object_index_from_name_index(object_name_index);

		if (old_object_index != NONE)
		{
			hs_object_destroy(old_object_index);
		}

		hs_object_create(object_name_index);
	}
}

void hs_object_destroy(long object_index);

void hs_object_destroy_by_name(short object_name_index)
{
	if (object_name_index != NONE)
	{
		long object_index = object_index_from_name_index(object_name_index);

		if (object_index != NONE)
		{
			hs_object_destroy(object_index);
		}
	}
}

void hs_object_create_containing(char const *name_string)
{
	hs_object_iterate_names_containing(name_string, hs_object_create);
}

void hs_object_create_clone_containing(char const *name_string)
{
	hs_object_iterate_names_containing(name_string, hs_object_create_clone);
}

void hs_object_create_anew_containing(char const *name_string)
{
	hs_object_iterate_names_containing(name_string, hs_object_create_anew);
}

void hs_object_destroy_containing(char const *name_string)
{
	hs_object_iterate_names_containing(name_string, hs_object_destroy_by_name);
}

void hs_object_teleport(long object_index, short flag_index)
{
	hs_object_orient(object_index, flag_index, true, true);
}

void hs_object_set_facing(long object_index, short flag_index)
{
	hs_object_orient(object_index, flag_index, false, true);
}

long hs_object_list_get_element(long object_list_index, short element_index)
{
	long reference_index;
	long object_index;

	for (object_index = object_list_get_first(object_list_index, &reference_index);
		element_index > 0 && object_index != NONE;
		object_index = object_list_get_next(object_list_index, &reference_index), element_index--)
	{
	}

	return object_index;
}

void hs_objects_delete_by_definition(long definition_index)
{
	c_object_iterator<object_datum> iterator;

	iterator.begin(_object_mask_all, 0);

	while (iterator.next())
	{
		object_datum *object = iterator.get_datum();

		if (object->definition_index == definition_index)
		{
			object_delete(iterator.get_index());
		}
	}

	objects_memory_compact();
}
