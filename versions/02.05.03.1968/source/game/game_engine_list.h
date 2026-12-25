#ifndef __GAME_ENGINE_LIST_H__
#define __GAME_ENGINE_LIST_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "saved_games/game_variant.h"

/* ---------- forward declarations */

class game_engine;

/* ---------- prototypes */

/* ---------- globals */

extern game_engine *game_engines[k_number_of_game_engine_types];

#endif // __GAME_ENGINE_LIST_H__
