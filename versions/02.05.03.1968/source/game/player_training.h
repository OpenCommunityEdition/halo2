#ifndef __PLAYER_TRAINING_H__
#define __PLAYER_TRAINING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

enum string_id;
struct player_action;

/* ---------- types */

/* a player profile keeps this: how often every piece of training was completed, in two bits */
struct s_player_training_profile_data
{
	unsigned long training_blob_bitvector_low;
	unsigned long training_blob_bitvector_high;
	long expansion[6];
};

/* ---------- prototypes */

/* ---------- globals */

extern bool player_training_debug;
extern bool player_training_disable;

#endif // __PLAYER_TRAINING_H__
