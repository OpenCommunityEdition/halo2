/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/cl_engine.h"
#include "memory/data.h"

/* ---------- prototypes */

void cs_command_reset(cs_command *command);

/* ---------- globals */

s_data_array *joint_command_script_data;
s_data_array *command_script_data;

/* ---------- code */

void cs_initialize_for_new_map(void)
{
	data_make_valid(command_script_data);
	data_make_valid(joint_command_script_data);
}

void cs_create_for_new_map(void)
{
}

void cs_dispose(void)
{
}

void cs_dispose_from_old_map(void)
{
	data_make_invalid(command_script_data);
	data_make_invalid(joint_command_script_data);
}

void cs_command_reset(cs_command *command) // static, but nothing calls it yet
{
	command->atom_type = NONE;
	command->ref_index = NONE;
	command->ref_index2 = NONE;
}
