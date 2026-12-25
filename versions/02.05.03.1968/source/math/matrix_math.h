#ifndef __MATRIX_MATH_H__
#define __MATRIX_MATH_H__
#pragma once

/* ---------- types */

union real_vector4d;

/* ---------- prototypes/MATRIX_MATH.CPP */

real_vector4d *subtract_vectors4d(real_vector4d const *a, real_vector4d const *b, real_vector4d *result);
real asin(real);

#endif // __MATRIX_MATH_H__
