#ifndef __MODEL_ANIMATIONS_H__
#define __MODEL_ANIMATIONS_H__
#pragma once

/* ---------- types */

struct animation;
class c_animation2_graph_navigator;
class c_animation2_impulse_navigator;
struct compressed_quaternion_6byte;
struct compressed_quaternion_8byte;
struct real_matrix4x3;
struct real_orientation;
union real_point3d;
struct real_quaternion;
union real_vector2d;
struct render_model_definition;

/* ---------- prototypes/MODEL_ANIMATIONS.CPP */

bool animation_is_compressed(animation const *animation);
short build_damage_animation_index(short damage_type, short damage_direction, short damage_part);
void animation_get_x_offsets(animation const *animation, real *key_frame_offset_reference, real *last_frame_offset_reference);
void animation_frame_get_xy_translation(animation const *animation, short frame_index, real_vector2d *offset);
void animation_set_frame_size(animation *animation);
short animation_update(c_animation2_graph_navigator *animation_graph_index, c_animation2_impulse_navigator *state, long *triggered_sound_index);
short animation_second_key_frame_index(animation const *animation);
short animation_sound_frame_index(animation const *animation);
void quaternion_decompress_8byte(compressed_quaternion_8byte const *compressed, real_quaternion *decompressed);
void quaternion_decompress_6byte(compressed_quaternion_6byte const *compressed, real_quaternion *decompressed);
void quaternion_decompress_6byte_renormalized(compressed_quaternion_6byte const *compressed, real_quaternion *decompressed);
void approximate_quaternion_decompress_6byte_renormalized(compressed_quaternion_6byte const *, real_quaternion *);
void quaternion_compress_8byte(real_quaternion const *decompressed, compressed_quaternion_8byte *compressed);
void quaternion_compress_6byte(real_quaternion const *decompressed, compressed_quaternion_6byte *compressed);
void inverse_kinematics_adjust_matrices(real_matrix4x3 *desired_hand_matrix, real_matrix4x3 *shoulder_matrix, real_matrix4x3 *elbow_matrix, real_matrix4x3 *hand_matrix);
void interpolate_node_orientations(short node_count, real_orientation *original_node_orientations, real_orientation *target_node_orientations, short frame_index, short frame_count);
void animation_get_keyframe_rotation(animation const *animation, real real_frame_index, short adjusted_node_index, short node_index, real_quaternion *result);
void animation_get_keyframe_translation(render_model_definition const *, short, animation const *, real, short, short, real_point3d *);
void animation_get_keyframe_scale(animation const *animation, real real_frame_index, short adjusted_node_index, short node_index, real *result);

#endif // __MODEL_ANIMATIONS_H__
