#ifndef __GLOW_H__
#define __GLOW_H__
#pragma once

/* ---------- types */

union real_vector3d;
struct render_animation;
struct render_lighting;

/* ---------- prototypes/GLOW.CPP */

void glow_initialize(void);
void glow_dispose(void);
void glow_initialize_for_new_map(void);
void glow_dispose_from_old_map(void);
long glow_new(long glow_definition_index);
void glow_delete(long glow_index);
void glow_submit(long object_index, long widget_index, render_lighting const *lighting, render_animation const *animation);
void nonuniform_cubic_spline_vector3d(real_vector3d *result, real_vector3d const *f0, real_vector3d const *f1, real_vector3d const *f2, real_vector3d const *f3, real t0, real t1, real t2, real t3, real t);
real nonuniform_cubic_spline(real f0, real f1, real f2, real f3, real t0, real t1, real t2, real t3, real t);
void glow_render(long object_index, long widget_index);

#endif // __GLOW_H__
