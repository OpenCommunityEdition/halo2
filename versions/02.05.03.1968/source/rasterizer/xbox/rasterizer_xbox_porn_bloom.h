#ifndef __RASTERIZER_XBOX_PORN_BLOOM_H__
#define __RASTERIZER_XBOX_PORN_BLOOM_H__
#pragma once

/* ---------- types */

union real_point2d;
union real_rectangle2d;
union real_vector4d;

/* ---------- prototypes/RASTERIZER_XBOX_PORN_BLOOM.CPP */

bool scale_up_setup(void *);
bool scale_down_setup(void *);
bool bloom_composite_setup(void *);
bool bloom_generic_get_register(long, real_rectangle2d const *, real_point2d const *, real_vector4d *, void *);

#endif // __RASTERIZER_XBOX_PORN_BLOOM_H__
