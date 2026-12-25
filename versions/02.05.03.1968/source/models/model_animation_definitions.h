#ifndef __MODEL_ANIMATION_DEFINITIONS_H__
#define __MODEL_ANIMATION_DEFINITIONS_H__
#pragma once

/* ---------- types */

struct animation;
struct animation_graph;

/* ---------- prototypes/MODEL_ANIMATION_DEFINITIONS.CPP */

void *animation_get_frame_data(animation const *animation, short frame_index);
void *animation_get_frame_info(animation const *animation, short frame_index, short size);
animation *animation_graph_get_animation(animation_graph const *, short);

#endif // __MODEL_ANIMATION_DEFINITIONS_H__
