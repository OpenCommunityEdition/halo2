#ifndef __SHADER_SETUP_H__
#define __SHADER_SETUP_H__
#pragma once

/* ---------- types */

struct s_shader_setup_data;

/* ---------- prototypes/SHADER_SETUP.CPP */

real shader_setup_compute_mipmap_lod(short, real, real);
void shader_setup(long, long, long, long, long, real, s_shader_setup_data *);
long shader_setup_get_global_lighting_model_index(long, long);

#endif // __SHADER_SETUP_H__
