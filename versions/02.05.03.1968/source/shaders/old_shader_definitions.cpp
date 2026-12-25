/* ---------- headers */

#include "cseries/cseries.h"
#include "shaders/old_shader_definitions.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\shaders\\old_shader_definitions.cpp"

/* ---------- code */

shader *shader_get_and_verify_type(shader const *shader, short shader_type)
{
	match_assert(THIS_FILE, 2447, shader);
	match_assert(THIS_FILE, 2448, shader->base.type==shader_type);

	return (struct shader *)shader;
}
