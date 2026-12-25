#ifndef __LIPSYNC_ANIMATION_H__
#define __LIPSYNC_ANIMATION_H__
#pragma once

/* ---------- headers */

#include "animations/animation_id.h"
#include "cseries/cseries.h"
#include "memory/static_arrays.h"

/* ---------- constants */

enum
{
	k_lipsync_total_slots = 12
};

/* ---------- types */

struct s_lipsync_packed_data
{
	c_animation_id mouth_replacement_animation_id;
	c_animation_id mouth_phoneme_animation_id;
	long sound_definition_index;
	real time;
	real speak_scale;
	char track_indices[k_lipsync_total_slots];
	char track_weights[k_lipsync_total_slots];
};

/* ---------- forward declarations */

class c_animation_manager;
struct real_orientation;
struct render_model_definition;
struct s_lipsync_header;
struct s_lipsync_key;
struct tag_data;

/* ---------- prototypes */

#endif // __LIPSYNC_ANIMATION_H__
