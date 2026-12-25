/* ---------- headers */

#include "cseries/cseries.h"
#include "math/real_math.h"
#include "rasterizer/rasterizer_vertex_definitions.h"

/* ---------- prototypes */

byte compress_real_to_int8_clamp(real z);
short compress_real_to_int16_clamp(real z);

/* ---------- public code */

byte compress_real_to_int8_clamp(
	real z)
{
	return (byte)real_to_long_round(PIN(z, 0.0f, 1.0f)*255.0f);
}

short compress_real_to_int16_clamp(
	real z)
{
	return (short)real_to_long_floor(PIN(z, -1.0f, 1.0f)*32767.5f);
}

real uncompress_int8_to_real(
	byte i)
{
	return i/255.0f;
}

real uncompress_int16_to_real(
	short i)
{
	return (2.0f*i + 1.0f)/65535.0f;
}
