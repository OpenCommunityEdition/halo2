/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"

/* ---------- prototypes */

bool bitmap_format_type_valid_depth(short format, short type, short depth);

/* ---------- code */

bool bitmap_format_is_compressed(short format)
{
	bool compressed = false;

	switch (format)
	{
	case _bitmap_format_dxt1:
	case _bitmap_format_dxt3:
	case _bitmap_format_dxt5:
		compressed = true;
		break;
	}

	return compressed;
}

/* The exponent is in the low bits, below the mantissa: this is not the usual layout. */
long bitmap_size_get_mipmap_pixel_size(short width, short height, short depth, short bitmap_format, short row_byte_alignment, short mipmap_index);

long bitmap_size_get_total_pixel_size(short width, short height, short depth, short bitmap_format, short row_byte_alignment, short mipmap_count)
{
	short mipmap_index;
	long pixel_size = 0;

	for (mipmap_index = 0; mipmap_index <= mipmap_count; mipmap_index++)
	{
		pixel_size += bitmap_size_get_mipmap_pixel_size(width, height, depth, bitmap_format, row_byte_alignment, mipmap_index);
	}

	return pixel_size;
}

void bitmap_byte_swap_pixels(bitmap_data *bitmap)
{
	return;
}

bool bitmap_format_type_valid_depth(short format, short type, short depth) // static, but nothing calls it yet
{
	return depth > 0 && depth <= k_maximum_bitmap_depth && (depth == 1 || type == _bitmap_type_3d);
}
