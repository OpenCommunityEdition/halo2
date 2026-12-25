#ifndef __XBOX_SOUND_CACHE_H__
#define __XBOX_SOUND_CACHE_H__
#pragma once

/* ---------- types */

struct sound_permutation;

/* ---------- prototypes/XBOX_SOUND_CACHE.CPP */

void sound_cache_sound_new(long tag_index, sound_permutation *sound);
char const *sound_cache_get_sound_cache_packet_name(char *, long);

#endif // __XBOX_SOUND_CACHE_H__
