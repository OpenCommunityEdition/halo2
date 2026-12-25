#ifndef __FONT_CACHE_H__
#define __FONT_CACHE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/static_arrays.h"
#include "text/font_group.h"
#include "text/unicode.h"

/* ---------- constants */

enum e_font_cache_flags
{
	_font_cache_block_bit = 0,
	_font_cache_load_bit,
	k_font_cache_flag_count
};

enum e_character_data_index
{
	_character_data_index_none = NONE
};

/* ---------- forward declarations */

struct font_character;
struct utf32;

/* ---------- prototypes */

/* ---------- globals */

extern bool g_font_cache_status;

#endif // __FONT_CACHE_H__
