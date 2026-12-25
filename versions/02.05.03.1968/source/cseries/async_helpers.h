#ifndef __ASYNC_HELPERS_H__
#define __ASYNC_HELPERS_H__
#pragma once

/* ---------- headers */

#include "cseries/async.h"
#include "tag_files/files.h"

/* ---------- constants */

enum file_open_disposition
{
	_open_disposition_open_existing = 0,
	_open_disposition_open_create_always,
	_open_disposition_create_new,
	_open_disposition_open_always,
	_open_disposition_open_always_create_directories,
	_open_disposition_truncate_existing,
	k_open_dispositions_count,
	k_open_disposition_none = NONE
};

enum
{
	_file_flag_no_buffering_bit = 0,
	_file_flag_random_access_bit,
	_file_flag_sequential_scan_bit,
	k_file_flags_count
};

enum e_write_position_flags
{
	_write_position_flush_bit = 0,
	k_write_position_flags_count
};

typedef c_flags<e_write_position_flags, unsigned long, k_write_position_flags_count> c_write_position_flags;

/* ---------- types */

struct s_compare_tasks_data
{
	file_handle handle;
	unsigned long offset;
	bool valid;
};

/* ---------- forward declarations */

struct async_task;
struct file_handle;
struct file_reference;

/* ---------- globals */

extern unsigned long k_maximum_async_read_size;
extern unsigned long k_maximum_async_write_size;

/* ---------- prototypes */

async_completion async_create_file_callback(async_task *in_task);
long async_create_file(char const *file_name, unsigned long desired_access, file_open_disposition creation_disposition, unsigned long flags_and_attributes, async_category category, async_priority priority, file_handle volatile *file, bool volatile *done);
long async_read_position(file_handle file, void *buffer, long size, long offset, async_category category, async_priority priority, long volatile *bytes_read, bool volatile *done);
long async_write_position(file_handle file, void *buffer, long size, long offset, async_category category, async_priority priority, long volatile *bytes_written, bool volatile *done);
long async_set_file_size(file_handle file, long size, async_category category, async_priority priority, bool volatile *success, bool volatile *done);
long async_read_entire_file(char const *path, void *buffer, unsigned long size, unsigned long volatile *file_size, async_category category, async_priority priority, bool volatile *success, bool volatile *done);
long async_close_file(file_handle file, async_category category, async_priority priority, bool volatile *done);
long async_get_file_size(file_handle file, unsigned long volatile *file_size, async_category category, async_priority priority, bool volatile *done);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct async_copy_progress;
struct async_task;
struct file_handle;

async_completion async_background_copy_file_callback(async_task *);
long async_background_copy_file(char const *, void *, async_category, async_priority, async_copy_progress *, bool const volatile *, bool volatile *);
long async_background_copy_file_from_existing_file(file_handle, file_handle, async_category, async_priority, async_copy_progress *, bool const volatile *, bool volatile *);
// does not compile yet: bool in_range(short const &, async_copy_status const &, async_copy_status const &);

#endif // __ASYNC_HELPERS_H__
