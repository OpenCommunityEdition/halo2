#ifndef __REMOTE_COMMAND_H__
#define __REMOTE_COMMAND_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- forward declarations */

union real_point3d;

/* ---------- prototypes */

bool remote_sound_command(long sound_command, void *command_data, long command_length);
void remote_command_process(void);
void remote_command_initialize(void);
void remote_command_dispose(void);
void remote_camera_force_update(void);

/* ---------- prototypes, from the map: names of parameters and place may be wrong */

struct observer_result;

bool remote_command_connect(char const *client_name);
bool remote_command_send(long command_type, void const *command_structure, long payload_size, void const *payload);
bool remote_scenario_update(void);
bool remote_camera_update(long user_index, observer_result const *result);
bool remote_add_object(long object_type, long new_object_count);
bool remote_modify_object(long object_type, long current_object_count, long scenario_datum_index, bool force_transmission);
bool remote_delete_object(long object_type, long pre_deletion_object_count, long deleted_scenario_datum_index);
bool remote_add_light(long original_light_count);
bool remote_modify_light(long current_light_count, long scenario_light_index, bool force_transmission);
bool remote_delete_light(long original_light_count, long scenario_light_index);
bool remote_hs_expression_send(char const *expression);
bool remote_tag_placement(unsigned long group_tag, char const *tag_path);

#endif // __REMOTE_COMMAND_H__
