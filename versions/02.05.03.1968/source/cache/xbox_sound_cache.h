#ifndef __XBOX_SOUND_CACHE_H__
#define __XBOX_SOUND_CACHE_H__
#pragma once

/* ---------- forward declarations */

struct sound_permutation;

/* ---------- prototypes/XBOX_SOUND_CACHE.CPP */

void sound_cache_sound_new(long tag_index, sound_permutation *sound);
char const *sound_cache_get_sound_cache_packet_name(char *buffer, long block_index);
void *sound_cache_get_sound_base_address(long cache_block_index);

#endif // __XBOX_SOUND_CACHE_H__
