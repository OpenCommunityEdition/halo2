#ifndef __CSERIES_WINDOWS_DEBUG_PC_H__
#define __CSERIES_WINDOWS_DEBUG_PC_H__
#pragma once

/* ---------- headers */

#include "tag_files/files.h"

/* ---------- prototypes */

long upload_crash_related_files_start(long maximum_file_count, s_file_reference *out_file_list);
void upload_crash_related_files_complete(void);

#endif // __CSERIES_WINDOWS_DEBUG_PC_H__
