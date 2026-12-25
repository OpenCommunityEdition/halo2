#ifndef __CACHE_FILES_WINDOWS_H__
#define __CACHE_FILES_WINDOWS_H__
#pragma once

/* ---------- headers */

#include "cache/cache_files.h"
#include "cseries/async.h"
#include "scenario/scenario.h"

/* ---------- constants */

/* The names are those of Halo 3, which has as many. */
enum e_cache_file_load_action
{
	_cache_file_load_action_precache_level = 0,
	_cache_file_load_action_request_level,
	_cache_file_load_action_console_command,
	_cache_file_load_action_precache_single_player_shared_level,
	_cache_file_load_action_introduction,
	_cache_file_load_action_precache_multiplayer_shared_level,
	_cache_file_load_action_precache_main_menu,
	k_cache_file_load_action_count,
	_cache_file_load_action_none = NONE
};

enum cache_file_status
{
	_cache_file_not_loaded = 0,
	_cache_file_pending,
	_cache_file_loading,
	_cache_file_loaded,
	_cache_file_failed_to_load
};

/* ---------- prototypes */

void cache_files_initialize(void);
void cache_files_dispose(void);
bool cache_file_open(char const *scenario_name, void *void_header);
void cache_file_close(void);
void cache_file_block_until_not_busy(void);
cache_file_status cache_files_get_file_status(char const *map_name);
void cache_files_copy_do_work(void);
bool cache_files_copy_in_progress(real *);
void cache_files_copy_halt(void);
long cache_file_round_up_read_size(long size);

/* ---------- globals */

extern bool display_precache_progress;
extern bool g_log_precache_progress;

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct cache_file_structure_bsp_header;
struct cache_file_tags_header;

void tags_header_register_vertex_buffers(cache_file_tags_header *);
void tags_header_deregister_vertex_buffers(cache_file_tags_header *);
void structure_bsp_header_register_vertex_buffers(cache_file_structure_bsp_header *structure_bsp_header);
void structure_bsp_header_deregister_vertex_buffers(cache_file_structure_bsp_header *structure_bsp_header);
// does not compile yet: bool cache_files_copy_start(char const *, cache_file_priority);
void cache_files_copy_set_priority(bool);

#endif // __CACHE_FILES_WINDOWS_H__
