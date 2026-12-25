#ifndef __ASYNC_CACHE_H__
#define __ASYNC_CACHE_H__
#pragma once

/* ---------- types */

struct async_cache;
struct async_cache_private_block;
struct async_task;

/* ---------- prototypes/ASYNC_CACHE.CPP */

// does not compile yet: async_cache *async_cache_initialize(char *, long, long, async_category, async_priority, async_priority, void (*)(long, void *, async_task *), async_completion (*)(async_task *), void (*)(long, void *));
void async_cache_dispose(async_cache *);
void *async_cache_internal_find(async_cache *, long);
void *async_cache_internal_get_slot(async_cache *);
async_cache_private_block *async_cache_private_block_get(async_cache *, void *);
void *async_cache_block_load(async_cache *, long);
void *async_cache_block_precache(async_cache *, long);
void *async_cache_block_loaded(async_cache *, long);
void *async_cache_block_complete(async_cache *, long);

#endif // __ASYNC_CACHE_H__
