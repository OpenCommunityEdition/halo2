#ifndef __VEHICLE_DEFINITIONS_H__
#define __VEHICLE_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "physics/physics_variables.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "units/unit_definitions.h"

/* ---------- types */

/* What follows the unit in the definition of a vehicle. */
struct _vehicle_definition
{
	unsigned long flags;
	short type;
	short control;
	physics_variable_speed speed;
	physics_variable_position turn;                  /* degrees */
	real wheel_circumference;
	real turn_rate;                                  /* degrees per second */
	real blur_speed;
};

struct vehicle_definition
{
	_object_definition object;
	_unit_definition unit;
	_vehicle_definition vehicle;
};

/* ---------- macros */

#define vehicle_definition_get(index) ((struct vehicle_definition *)tag_get(VEHICLE_DEFINITION_TAG, index))

#endif // __VEHICLE_DEFINITIONS_H__
