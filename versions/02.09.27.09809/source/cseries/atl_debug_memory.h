#ifndef __ATL_DEBUG_MEMORY_H__
#define __ATL_DEBUG_MEMORY_H__
#pragma once

/* The inline functions of ATL get their memory from debug_malloc in the tag programs. Include this instead of the first header of ATL; the
file's own name is a guess. */

/* ---------- headers */

#include "cseries/debug_memory.h"

#include <windows.h>
#include <atldef.h>
#include <malloc.h>
#include <stdlib.h>

/* ---------- constants */

#define ATL_FOLDER "C:\\Program Files\\Microsoft Visual Studio .NET 2003\\VC7\\ATLMFC\\INCLUDE\\"

/* ---------- macros */

#define malloc(size) match_malloc(ATL_FILE, __LINE__, size)
#define free(pointer) match_free(ATL_FILE, __LINE__, pointer)

/* ---------- headers of ATL */

#define ATL_FILE ATL_FOLDER "atlalloc.h"
#include <atlalloc.h>
#undef ATL_FILE

#define ATL_FILE ATL_FOLDER "atlconv.h"
#include <atlconv.h>
#undef ATL_FILE

#define ATL_FILE ATL_FOLDER "atlmem.h"
#include <atlmem.h>
#undef ATL_FILE

#undef malloc
#undef free

#endif // __ATL_DEBUG_MEMORY_H__
