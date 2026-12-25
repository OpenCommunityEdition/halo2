#ifndef __SAVED_GAME_FILES_H__
#define __SAVED_GAME_FILES_H__
#pragma once

#include "input/input.h"
#include "cseries/cseries.h"
#include "memory/static_arrays.h"

/* ---------- constants */

enum e_saved_game_file_type
{
	_saved_game_file_type_player_profile = 0,
	_saved_game_file_type_game_variant_slayer,
	_saved_game_file_type_game_variant_koth,
	_saved_game_file_type_game_variant_race,
	_saved_game_file_type_game_variant_oddball,
	_saved_game_file_type_game_variant_juggernaut,
	_saved_game_file_type_game_variant_headhunter,
	_saved_game_file_type_game_variant_ctf,
	_saved_game_file_type_game_variant_assault,
	_saved_game_file_type_game_variant_territories,
	_saved_game_file_type_playlist,
	k_number_of_saved_game_file_types,

	k_first_game_variant_saved_game_file_type = _saved_game_file_type_game_variant_slayer,
	k_last_game_variant_saved_game_file_type = _saved_game_file_type_game_variant_territories
};

enum e_saved_game_file_error
{
	_saved_game_file_error_none = 0,
	_saved_game_file_error_no_free_slots,
	_saved_game_file_error_need_more_space,
	_saved_game_file_error_corrupt,
	_saved_game_file_error_unknown
};

enum
{
	k_maximum_enumerated_saved_game_files_any_type_per_memory_unit = 4096,
	k_saved_game_file_display_name_length = 128
};

/* What an index of a saved game file is made of. */
enum
{
	_saved_game_file_index_type_first_bit = 0,
	_saved_game_file_index_type_last_bit = 3,
	_saved_game_file_index_memory_unit_first_bit = 4,
	_saved_game_file_index_memory_unit_last_bit = 7,
	_saved_game_file_index_enumerated_index_first_bit = 8,
	_saved_game_file_index_enumerated_index_last_bit = 20,
	_saved_game_file_index_default_bit = 21,
	_saved_game_file_index_salt_first_bit = 22,
	_saved_game_file_index_salt_last_bit = 30
};

/* ---------- forward declarations */

enum e_controller_index;
enum e_game_variant_type;
enum e_memory_unit;
enum e_map_memory_configuration;
struct file_reference;
struct game_variant;

/* ---------- types */

struct s_enumerated_saved_game_file
{
	c_static_string<20> directory_path;
	c_static_wchar_string<17> display_name;
	e_saved_game_file_type type;
	byte unused;
	c_enum<e_language, char, 0, k_language_count> original_language;
};

struct s_mini_saved_game_io_completion
{
	bool volatile done;
	bool volatile cancel;
	bool success;
	e_saved_game_file_error error;
};

struct s_saved_game_io_completion : public s_mini_saved_game_io_completion
{
	/* a write keeps its c_saved_game_metadata_updater here, see get_metadata_updater_pointer */
	char full_path[256];
	real volatile progress;
};

/* ---------- prototypes */

void saved_game_files_initialize(void);
void saved_game_files_dispose(void);
void saved_game_files_enumerate_available_to_controller(char controller_index, unsigned short saved_game_file_type, unsigned short *number_of_profiles, long *const saved_game_file_indices, bool include_default_files);
unsigned short *saved_game_file_get_display_name(long index);
long create_enumerated_saved_game_file(unsigned short saved_game_file_type, char local_player_index, unsigned short *const display_name);
void delete_enumerated_saved_game_file(long saved_game_file_index);
bool saved_game_file_open(file_reference *saved_game_file, long saved_game_file_index);
bool saved_game_file_close(file_reference *saved_game_file, long index);
bool saved_game_file_name_unique(unsigned short *name);
char *saved_game_files_build_ascii_memory_unit_pathname(e_memory_unit memory_unit, char *buffer, short buffer_length);
bool saved_game_file_get_path_to_enclosing_directory(long index, char *const full_path);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct file_reference;

unsigned short *saved_game_files_build_unicode_memory_unit_pathname(e_memory_unit, unsigned short *, short);
unsigned short saved_game_file_get_type(long index);
void enumerate_memory_units_test(void);
void saved_game_files_delete_all_custom_profiles(void);
void saved_game_files_notify_memory_units_changed(void);
void saved_game_file_get_useable_untitled_profile_name(unsigned short *const display_name);
bool synchronize_metadata_display_name_with_profile_name(long index, unsigned short *game_display_name);
bool saved_game_files_take_mutex(void);
void saved_game_files_release_mutex(void);
short saved_game_perform_file_system_checks(void);
void saved_game_file_remember_player1_last_used_profile_directory(char *const directory_path);
bool saved_game_file_retrieve_player1_last_used_profile_directory(char *const directory_path);
void saved_game_file_remember_last_used_multiplayer_variant_directory(char *const directory_path);
bool saved_game_file_retrieve_last_used_multiplayer_variant_directory(char *const directory_path);
long saved_game_file_find_profile_index_for_directory_path(char *const directory_path, short saved_game_file_type);
void saved_game_file_remember_last_used_multiplayer_map(char const *map_name);
bool saved_game_file_retrieve_last_used_multiplayer_map(char *, long);
bool saved_game_file_generate_checksum(file_reference &, unsigned char *const);
bool saved_game_file_generate_checksum_for_buffer(unsigned char *, long, unsigned char *const);

#endif // __SAVED_GAME_FILES_H__
