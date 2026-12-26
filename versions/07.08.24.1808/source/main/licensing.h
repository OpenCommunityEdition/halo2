#ifndef __LICENSING_H__
#define __LICENSING_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

/* An assertion names _licsec_TOTAL_SIZE; the others are ours. */
enum
{
	_licsec_unknown0 = 0,
	_licsec_unlicensed,
	_licsec_TOTAL_SIZE
};

/* ---------- globals */

extern bool g_licsec[_licsec_TOTAL_SIZE];

/* ---------- inlines */

/* nothing is left of it in the tools */
inline void licensing_update(void)
{
}

inline bool licensing_get(long offset)
{
	match_assert("e:\\h2v\\main\\source\\main\\licensing.h", 145, offset >= 0 && offset < _licsec_TOTAL_SIZE);

	return g_licsec[offset];
}

#endif // __LICENSING_H__
