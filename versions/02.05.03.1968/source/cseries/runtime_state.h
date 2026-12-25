#ifndef __RUNTIME_STATE_H__
#define __RUNTIME_STATE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

enum
{
	k_runtime_state_size = 0x23000
};

/* ---------- forward declarations */

struct s_data_array;
struct memory_pool;

/* ---------- prototypes */

void runtime_state_initialize(void);
void runtime_state_dispose(void);
void runtime_state_initialize_for_new_map(void);
void runtime_state_dispose_from_old_map(void);
void *runtime_state_malloc(char const *name, char const *type, long size);
s_data_array *runtime_state_data_new(char const *name, long maximum_count, long size);
memory_pool *runtime_state_memory_pool_new(char const *name, long size);
void *runtime_state_allocate_buffer(long size);
void runtime_state_free_buffer(void *buffer);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct file_reference;

void runtime_state_save_default(void);
void runtime_state_load_default(void);
void runtime_state_save_core(char const *);
void runtime_state_load_core(char const *);
bool runtime_state_upload_init(file_reference *);
bool runtime_state_upload_query(file_reference *);
void runtime_state_upload_complete(void);

#endif // __RUNTIME_STATE_H__
