#ifndef __USER_INTERFACE_MEMORY_H__
#define __USER_INTERFACE_MEMORY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- prototypes */

bool user_interface_memory_initialize(unsigned int size);
void user_interface_memory_dispose(void);
void *user_interface_malloc(unsigned int size);
void *user_interface_calloc(unsigned int size);
void *user_interface_realloc(void *ptr, unsigned int size);
void user_interface_free(void *ptr);
void user_interface_memory_pool_verify(void);
void *operator new(unsigned int size, long unused0, long unused1);
void operator delete(void *ptr, long unused0, long unused1);

#endif // __USER_INTERFACE_MEMORY_H__
