#ifndef __CINEMATICS_H__
#define __CINEMATICS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum
{
	MAXIMUM_ACTIVE_CINEMATIC_TITLES = 4
};

/* ---------- forward declarations */

enum string_id;
union rectangle2d;

/* ---------- types */

struct cinematic_title_datum
{
	short title_index;
	short lifetime;
};

struct cinematic_globals_definition
{
	real letter_box_amount;
	long letter_box_last_game_time;
	bool letter_box;
	bool cinematic_in_progress;
	bool cinematic_skip_in_progress;
	bool cinematic_suppress_bsp_object_creation;
	cinematic_title_datum active_titles[MAXIMUM_ACTIVE_CINEMATIC_TITLES];
};

/* ---------- prototypes */

void cinematic_initialize(void);
void cinematic_dispose(void);
void cinematic_initialize_for_new_map(void);
void cinematic_dispose_from_old_map(void);
void cinematic_start(void);
bool cinematic_can_be_skipped(void);
void cinematic_skip_start(void);
void cinematic_skip_stop(void);
void cinematic_show_letterbox(bool show);
void draw_quad(rectangle2d *rect, unsigned long color);
void cinematic_set_title(short index);
void cinematic_set_title_delayed(short index, real delay);
void cinematic_force_title(short index);
void cinematic_render(void);
void cinematic_stop(void);
bool cinematic_in_progress(void);

/* ---------- globals */

extern long g_letter_box_style;
extern cinematic_globals_definition *cinematic_globals;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

union real_point3d;
union real_vector3d;

void cinematic_suppress_bsp_object_creation(bool suppress);
void cinematic_dolly_start(long, char const *);
void cinematic_dolly_stop(real);
real cinematic_dolly_get_field_of_view_scale(real_point3d const *, real_vector3d const *);

#endif // __CINEMATICS_H__
