#ifndef __OBJECT_PLACEMENT_H__
#define __OBJECT_PLACEMENT_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

enum e_object_bsp_placement_policy;
enum e_object_type;
struct object_definition;
struct object_placement_data;
struct s_scenario_object;
struct scenario;
struct scenario_object_palette_entry;
struct tag_block;

/* ---------- prototypes */

void object_placement_initialize(void);
void object_placement_dispose(void);
void object_placement_initialize_for_new_map(void);
void object_placement_dispose_from_old_map(void);
void object_placement_initialize_for_new_structure_bsp(void);
void object_placement_dispose_from_old_structure_bsp(void);
bool object_placement_data_new_from_scenario_object(short, s_scenario_object const *, tag_block *, object_placement_data *);
bool object_placement_inside_structure_bsp(short object_type, s_scenario_object const *scenario_object);
tag_block *scenario_get_object_type_scenario_datums(scenario *scenario, short object_type, long *size);
tag_block *scenario_get_object_type_scenario_palette(scenario *scenario, short object_type);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

void object_placement_create_objects(long);

#endif // __OBJECT_PLACEMENT_H__
