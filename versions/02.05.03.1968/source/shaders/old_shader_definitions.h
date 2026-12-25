#ifndef __OLD_SHADER_DEFINITIONS_H__
#define __OLD_SHADER_DEFINITIONS_H__
#pragma once

/* ---------- types */

struct shader;

/* ---------- prototypes/OLD_SHADER_DEFINITIONS.CPP */

shader *shader_get_and_verify_type(shader const *shader, short shader_type);

#endif // __OLD_SHADER_DEFINITIONS_H__
