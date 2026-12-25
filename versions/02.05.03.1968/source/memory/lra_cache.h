#ifndef __LRA_CACHE_H__
#define __LRA_CACHE_H__
#pragma once

/* ---------- types */

struct lra_cache;

/* ---------- prototypes/LRA_CACHE.CPP */

lra_cache *lra_new(char *name, long size, void (*new_block_proc)(void *, void *), void (*purge_block_proc)(void *), void *base_address);
void lra_dispose(lra_cache *cache);
void lra_flush(lra_cache *cache);
void *lra_allocate(lra_cache *cache, long size, void *reference);
void lra_free(lra_cache *cache, void *pointer);
bool lra_is_locked(lra_cache *, void *);
void lra_lock(lra_cache *cache, void *pointer);
void lra_unlock(lra_cache *cache, void *pointer);
unsigned char lra_full(lra_cache *cache);

#endif // __LRA_CACHE_H__
