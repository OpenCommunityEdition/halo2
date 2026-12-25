#ifndef __SOURCE_CONTROL_SOURCE_DEPOT_H__
#define __SOURCE_CONTROL_SOURCE_DEPOT_H__
#pragma once

/* ---------- prototypes/SOURCE_CONTROL_SOURCE_DEPOT.CPP */

bool source_depot_edit_file(char const *path);
bool source_depot_revert_file(char const *path);
bool source_depot_sync_file(char const *path);
bool source_depot_force_sync_file(char const *path);
bool source_depot_move_file(char const *old_path, char const *new_path);

#endif // __SOURCE_CONTROL_SOURCE_DEPOT_H__
