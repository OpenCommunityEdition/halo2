#ifndef __RENDER_SPRITE_H__
#define __RENDER_SPRITE_H__
#pragma once

/* ---------- types */

struct build_sprite_data;
union real_argb_color;
union real_point3d;
union real_vector3d;
struct shader_effect;

/* ---------- prototypes/RENDER_SPRITE.CPP */

void build_sprite_prepare_for_window(void);
void build_sprites_submission_begin(build_sprite_data *);
void build_sprites_begin(build_sprite_data *data, short maximum_sprite_count, long bitmap_group_index, shader_effect const *shader, unsigned long flags);
void build_sprites_end(build_sprite_data *data);
bool build_sprites_submission_get_done(build_sprite_data *);
void build_sprite(build_sprite_data *data, short mode, short sequence_index, short sprite_index, real_point3d const *untransformed_origin, real_vector3d const *untransformed_direction, real rotation, real scale, real_argb_color const *color, real fade, unsigned long flags);
real build_sprite_compute_vertex_fade(short fade_mode, real_point3d const *viewer_point, real_vector3d const *viewer_normal);
void build_sprite_rotational(build_sprite_data *data, unsigned long flags, short first_sequence_index, short sprite_index, real_point3d const *untransformed_origin, real_vector3d const *untransformed_axis_of_rotation, real rotation, real scale, real_argb_color const *color, real fade);

#endif // __RENDER_SPRITE_H__
