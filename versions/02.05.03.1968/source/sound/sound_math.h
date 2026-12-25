#ifndef __SOUND_MATH_H__
#define __SOUND_MATH_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "memory/static_arrays.h"

/* ---------- constants */

enum e_sound_speaker
{
	_speaker_front_left = 0,
	_speaker_front_right,
	_speaker_back_left,
	_speaker_back_right,
	k_number_of_positional_speakers,

	_speaker_center = k_number_of_positional_speakers,
	k_number_of_positional_speakers_plus_center
};

/* ---------- prototypes */

#endif // __SOUND_MATH_H__
