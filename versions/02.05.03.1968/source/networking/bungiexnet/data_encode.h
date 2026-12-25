#ifndef __DATA_ENCODE_H__
#define __DATA_ENCODE_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"

/* ---------- constants */

/* The encoding of a structure is a list of these, _encode_end is the last one. */
enum
{
	_encode_byte = 0,
	_encode_word,
	_encode_dword,
	_encode_qword,
	_encode_float,
	_encode_double,
	_encode_ascii_string,                            /* the next word is the maximum number of characters */
	_encode_utf16_string,
	_encode_utf32_string,
	_encode_pad,                                     /* the next word is the number of bytes */
	_encode_raw,
	_encode_array,                                   /* a word with the number of elements, the next word is the maximum; ends with _encode_end */
	_encode_end,
	k_number_of_encoding_tokens
};

/* ---------- prototypes/DATA_ENCODE.CPP */

bool data_encode(void *, long, unsigned short *, void *, long *, bool);
bool data_decode(void *, long, unsigned short *, void *, long, bool);
real BYTE_SWAPPED_FLOAT_PTR(real *);
double BYTE_SWAPPED_DOUBLE_PTR(double *);

#endif // __DATA_ENCODE_H__
