#ifndef __RENDER_OBJECTS_H__
#define __RENDER_OBJECTS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "interface/first_person_weapons.h"
#include "memory/data.h"
#include "models/render_model_definitions.h"
#include "render/render.h"
#include "render/shader_extern_info.h"

/* ---------- forward declarations */

struct real_matrix4x3;
struct shader_extern_info;
union real_point3d;
struct render_lighting;
struct light_definition;

/* ---------- constants */

enum
{
	k_maximum_cached_object_render_states = 256,
	k_number_of_player_windows = 4
};

/* ---------- types */

/* An element of cached_object_render_states. */
struct object_render_state
{
	short identifier;
	bool lighting_valid;                         /* the radiosity has been sampled */
	bool distant_lights_valid;                   /* render_info.lighting has been built from it */
	long object_index;
	long refresh_frame_index;
	long render_frame_index;
	real_point3d refresh_sample_position;
	render_radiosity radiosity;
	render_radiosity desired_radiosity;
	shader_extern_info render_info;
	char last_level_of_detail_rendered[k_number_of_player_windows];
	char last_rendered_permutation_indices[k_number_of_player_windows][MAXIMUM_REGIONS_PER_MODEL];
};

struct s_render_object_globals
{
	long first_person_camera_object_index;
	long first_person_model_count;
	render_first_person_model first_person_models[MAXIMUM_NUMBER_OF_FIRST_PERSON_MODELS];
	light_definition const *lightmap_shadow_light_definition; /* only ever written */
	byte unknown343C[0x8]; /* 0x343C */
};

/* ---------- prototypes */

void render_objects_initialize(void);
void render_objects_initialize_for_new_map(void);
void render_objects_dispose_from_old_map(void);
void render_objects_dispose(void);
void render_objects_prepare_for_window(void);
bool render_object_should_be_lit(long object_index, light_definition const *light, long light_index, long light_object_index, bool *is_first_person_object);
bool render_object_should_cast_shadow(long object_index, light_definition const *light, long light_index, long light_object_index);
void render_debug_objects(void);
render_lighting *object_get_cached_render_lighting(long object_index, real level_of_detail_pixels);
bool render_object_should_be_visible(long object_index, bool *is_first_person_object);

/* ---------- globals */

extern s_render_object_globals render_object_globals;
extern bool render_debug_fake_lightprobes;
extern bool render_debug_object_lighting;
extern bool render_debug_object_lighting_refresh;
extern bool debug_objects;
extern s_data_array *cached_object_render_states;
extern bool debug_inactive_objects;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct s_render_submission_parameters;
struct s_rendered_model_storage;

void render_objects_rendered_model_storage_reset(void);
void render_build_submission_parameters_for_object(long, unsigned long, s_render_submission_parameters *);
void render_build_submission_parameters_for_first_person_model(long, unsigned long, s_render_submission_parameters *);
s_rendered_model_storage *render_get_rendered_model_storage_from_object(long);
s_rendered_model_storage *render_get_rendered_model_storage_from_first_person_model(long);
void render_objects_submit_visible_objects(void);
void render_objects_submit_lit_objects(light_definition const *, long, long);

#endif // __RENDER_OBJECTS_H__
