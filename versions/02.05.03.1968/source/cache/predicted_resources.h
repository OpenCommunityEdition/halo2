#ifndef __PREDICTED_RESOURCES_H__
#define __PREDICTED_RESOURCES_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "main/console.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

enum e_predicted_resource_type
{
	_predicted_resource_bitmap = 0,
	_predicted_resource_sound,
	_predicted_resource_render_model_geometry,
	_predicted_resource_cluster_geometry,
	_predicted_resource_lightmap_cluster_geometry,
	_predicted_resource_lightmap_scenery_object_geometry,
	k_number_of_predicted_resource_types
};

/* ---------- forward declarations */

struct structure_bsp;

/* ---------- types */

struct predicted_resource
{
	short type;
	short resource_index;
	long tag_index;
};

/* ---------- globals */

#ifdef TAG_BUILD
extern tag_block_definition predicted_resource_block;
#endif

/* ---------- prototypes */

void predicted_resources_initialize(void);
void predicted_resources_dispose(void);
void predicted_resources_initialize_for_new_map(void);
void predicted_resources_dispose_from_old_map(void);
void predicted_resources_initialize_for_new_structure_bsp(void);
void predicted_resources_dispose_from_old_structure_bsp(void);
void predicted_resources_precache(tag_block *predicted_resources);
long predicted_resources_get_global_scenario_structure_bsp_block_index(structure_bsp *structure);

#endif // __PREDICTED_RESOURCES_H__
