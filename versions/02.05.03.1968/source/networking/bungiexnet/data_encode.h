#ifndef __DATA_ENCODE_H__
#define __DATA_ENCODE_H__
#pragma once

/* ---------- types */

/* ---------- prototypes/DATA_ENCODE.CPP */

bool data_encode(void *, long, unsigned short *, void *, long *, bool);
bool data_decode(void *, long, unsigned short *, void *, long, bool);
real BYTE_SWAPPED_FLOAT_PTR(real *);
double BYTE_SWAPPED_DOUBLE_PTR(double *);

#endif // __DATA_ENCODE_H__
