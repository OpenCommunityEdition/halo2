#ifndef __SOUND_ENVIRONMENT_DEFINITIONS_H__
#define __SOUND_ENVIRONMENT_DEFINITIONS_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "tag_files/tag_groups.h"

/* ---------- macros */

#define SOUND_ENVIRONMENT_DEFINITION_TAG 'snde'

#define sound_environment_get(index) \
	((index) == NONE ? &default_sound_environment : (struct sound_environment *)tag_get(SOUND_ENVIRONMENT_DEFINITION_TAG, index))

/* ---------- types */

struct sound_environment
{
	long pad1;
	short priority;
	unsigned short pad2;
	real room_intensity;
	real room_intensity_hf;
	real room_rolloff_factor;
	real decay_time;
	real decay_hf_ratio;
	real reflections_intensity;
	real reflections_delay;
	real reverb_intensity;
	real reverb_delay;
	real diffusion;
	real density;
	real hf_reference;
	long unused[4];
};

/* ---------- globals */

extern sound_environment const default_sound_environment;

#endif // __SOUND_ENVIRONMENT_DEFINITIONS_H__
