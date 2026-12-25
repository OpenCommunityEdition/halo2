/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmap_drawing.h"
#include "bitmaps/bitmap_macros.h"
#include "bitmaps/bitmaps.h"
#include "math/integer_math.h"
#include "math/real_math.h"

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\bitmaps\\bitmap_drawing.cpp"

/* How the pixels of a line are copied. */
enum
{
	_bitmap_copy_none = 0,
	_bitmap_copy_16bit,
	_bitmap_copy_a1r5g5b5_to_r5g6b5,
	_bitmap_copy_r5g6b5_to_a1r5g5b5,
	_bitmap_copy_r5g6b5_to_a8r8g8b8,
	_bitmap_copy_a4r4g4b4_to_a8r8g8b8,
	_bitmap_copy_a8r8g8b8,
	_bitmap_copy_a8r8g8b8_to_a1r5g5b5,
	_bitmap_copy_a8r8g8b8_to_r5g6b5,
	_bitmap_copy_a8r8g8b8_to_a4r4g4b4,
	_bitmap_copy_a8r8g8b8_blend,
	_bitmap_copy_a4r4g4b4_to_a8r8g8b8_blend,
	_bitmap_copy_a8r8g8b8_modulate,
	_bitmap_copy_a4r4g4b4_to_a8r8g8b8_modulate_blend,
	_bitmap_copy_a8r8g8b8_modulate_blend,
	NUMBER_OF_BITMAP_COPY_TRANSLATIONS
};

/* ---------- macros */

#define PIXEL32_TO_PIXEL16_565(pixel) ((word)((((pixel) & 0xff) >> 3) | (((((pixel) >> 8) & 0xff) >> 2) << 5) | (((((pixel) >> 16) & 0xff) >> 3) << 11)))

#define PIXEL32_TO_PIXEL16_1555(pixel) ((word)(((PIXEL32_ALPHA(pixel) ? 0x80 : 0) << 8) | ((PIXEL32_RED(pixel) >> 3) << 10) | ((PIXEL32_GREEN(pixel) >> 3) << 5) | (PIXEL32_BLUE(pixel) >> 3)))

#define PIXEL32_TO_PIXEL16_4444_COLOR(color) ((((color) >> 16) & 0xf000) | (((color) >> 12) & 0xf00) | (((color) >> 8) & 0xf0) | (((color) >> 4) & 0xf))

#define PIXEL32_MODULATE(pixel, color) \
	PIXEL32_FROM_ARGB( \
		(PIXEL32_ALPHA(pixel) * PIXEL32_ALPHA(color)) >> 8, \
		(PIXEL32_RED(pixel) * PIXEL32_RED(color)) >> 8, \
		(PIXEL32_GREEN(pixel) * PIXEL32_GREEN(color)) >> 8, \
		(PIXEL32_BLUE(pixel) * PIXEL32_BLUE(color)) >> 8)

#define PIXEL32_BLEND(source, destination, alpha, inverse_alpha) \
	PIXEL32_FROM_ARGB( \
		MAX(alpha, PIXEL32_ALPHA(destination)), \
		((PIXEL32_RED(source) * (alpha)) >> 8) + ((PIXEL32_RED(destination) * (inverse_alpha)) >> 8), \
		((PIXEL32_GREEN(source) * (alpha)) >> 8) + ((PIXEL32_GREEN(destination) * (inverse_alpha)) >> 8), \
		((PIXEL32_BLUE(source) * (alpha)) >> 8) + ((PIXEL32_BLUE(destination) * (inverse_alpha)) >> 8))

#define PIXEL16_1555_TO_PIXEL16_565(pixel) ((word)((((pixel) << 1) & 0xffc0) | ((pixel) & 0x3f)))

#define PIXEL16_565_TO_PIXEL16_1555(pixel) ((word)((((pixel) >> 1) & 0x7fe0) | ((pixel) & 0x1f)))

#define PIXEL16_4444_COMPONENT(pixel, shift) (((pixel) >> (shift)) & 0xf)

/* The product of two components of 4 bits has 8. */
#define PIXEL16_4444_MODULATE(pixel, color) \
	PIXEL32_FROM_ARGB( \
		PIXEL16_4444_COMPONENT(pixel, 12) * PIXEL16_4444_COMPONENT(color, 12), \
		PIXEL16_4444_COMPONENT(pixel, 8) * PIXEL16_4444_COMPONENT(color, 8), \
		PIXEL16_4444_COMPONENT(pixel, 4) * PIXEL16_4444_COMPONENT(color, 4), \
		PIXEL16_4444_COMPONENT(pixel, 0) * PIXEL16_4444_COMPONENT(color, 0))

/* ---------- globals */

/* From the format of the source to that of the destination, for each combination of the flags. */
short translation_table[NUMBER_OF_BITMAP_FORMATS][NUMBER_OF_BITMAP_FORMATS][1 << NUMBER_OF_BITMAP_COPY_FLAGS] =
{
	{0}, // a8
	{0}, // y8
	{0}, // ay8
	{0}, // a8y8
	{0}, // unused1
	{0}, // unused2
	{ // r5g6b5
		{0}, // a8
		{0}, // y8
		{0}, // ay8
		{0}, // a8y8
		{0}, // unused1
		{0}, // unused2
		{_bitmap_copy_16bit}, // r5g6b5
		{0}, // unused3
		{0}, // a1r5g5b5
		{0}, // a4r4g4b4
		{0}, // x8r8g8b8
		{_bitmap_copy_r5g6b5_to_a8r8g8b8, _bitmap_copy_r5g6b5_to_a8r8g8b8} // a8r8g8b8
	},
	{0}, // unused3
	{0}, // a1r5g5b5
	{ // a4r4g4b4
		{0}, // a8
		{0}, // y8
		{0}, // ay8
		{0}, // a8y8
		{0}, // unused1
		{0}, // unused2
		{0}, // r5g6b5
		{0}, // unused3
		{0}, // a1r5g5b5
		{_bitmap_copy_16bit}, // a4r4g4b4
		{0}, // x8r8g8b8
		{_bitmap_copy_a4r4g4b4_to_a8r8g8b8, _bitmap_copy_a4r4g4b4_to_a8r8g8b8_blend, _bitmap_copy_none, _bitmap_copy_a4r4g4b4_to_a8r8g8b8_modulate_blend} // a8r8g8b8
	},
	{ // x8r8g8b8
		{0}, // a8
		{0}, // y8
		{0}, // ay8
		{0}, // a8y8
		{0}, // unused1
		{0}, // unused2
		{_bitmap_copy_a8r8g8b8_to_r5g6b5}, // r5g6b5
		{0}, // unused3
		{0}, // a1r5g5b5
		{0}, // a4r4g4b4
		{0}, // x8r8g8b8
		{_bitmap_copy_a8r8g8b8, _bitmap_copy_a8r8g8b8, _bitmap_copy_a8r8g8b8_modulate, _bitmap_copy_a8r8g8b8_modulate} // a8r8g8b8
	},
	{ // a8r8g8b8
		{0}, // a8
		{0}, // y8
		{0}, // ay8
		{0}, // a8y8
		{0}, // unused1
		{0}, // unused2
		{_bitmap_copy_a8r8g8b8_to_r5g6b5}, // r5g6b5
		{_bitmap_copy_a8r8g8b8_to_a4r4g4b4}, // unused3
		{_bitmap_copy_a8r8g8b8_to_a1r5g5b5}, // a1r5g5b5
		{0}, // a4r4g4b4
		{0}, // x8r8g8b8
		{_bitmap_copy_a8r8g8b8, _bitmap_copy_a8r8g8b8_blend, _bitmap_copy_a8r8g8b8_modulate, _bitmap_copy_a8r8g8b8_modulate_blend} // a8r8g8b8
	},
	{0}, // unused4
	{0}, // unused5
	{0}, // dxt1
	{0}, // dxt3
	{0}, // dxt5
	{0}, // p8-bump
	{0}, // p8
};

/* ---------- public code */

void bitmap_copy(bitmap_data *destination, point2d const *destination_point, rectangle2d const *destination_clip_rectangle, bitmap_data const *source, rectangle2d const *source_rectangle, unsigned long color, short flags)
{
	rectangle2d source_bounds;
	rectangle2d destination_bounds;
	point2d source_point;
	point2d adjusted_destination_point;

	match_assert(THIS_FILE, 464, destination && source);

	set_rectangle2d(&source_bounds, 0, 0, source->width, source->height);
	if (source_rectangle)
	{
		intersect_rectangles2d(source_rectangle, &source_bounds, &source_bounds);
	}
	set_point2d(&source_point, source_bounds.x0, source_bounds.y0);

	set_rectangle2d(&destination_bounds, 0, 0, destination->width, destination->height);
	if (destination_clip_rectangle)
	{
		intersect_rectangles2d(destination_clip_rectangle, &destination_bounds, &destination_bounds);
	}

	if (destination_point)
	{
		offset_rectangle2d(&source_bounds, destination_point->x, destination_point->y);
	}
	offset_rectangle2d(&source_bounds, -source_point.x, -source_point.y);

	if (intersect_rectangles2d(&source_bounds, &destination_bounds, &source_bounds))
	{
		short translation;
		pixel32 converted_color;
		short y;

		set_point2d(&adjusted_destination_point, source_bounds.x0, source_bounds.y0);
		if (destination_point)
		{
			offset_rectangle2d(&source_bounds, -destination_point->x, -destination_point->y);
		}
		offset_rectangle2d(&source_bounds, source_point.x, source_point.y);

		match_assert(THIS_FILE, 486, adjusted_destination_point.x>=0);
		match_assert(THIS_FILE, 487, adjusted_destination_point.y>=0);
		match_vassert(THIS_FILE, 490, adjusted_destination_point.x + rectangle2d_width(&source_bounds)<=destination->width, csprintf(temporary, "#%d+#%d(#%d,#%d)<=#%d", adjusted_destination_point.x, rectangle2d_width(&source_bounds), source_bounds.x0, source_bounds.x1, destination->width));
		match_vassert(THIS_FILE, 493, adjusted_destination_point.y + rectangle2d_height(&source_bounds)<=destination->height, csprintf(temporary, "#%d+#%d(#%d,#%d)<=#%d", adjusted_destination_point.y, rectangle2d_height(&source_bounds), source_bounds.y0, source_bounds.y1, destination->height));

		translation = translation_table[source->format][destination->format][flags];
		if (!translation)
		{
			match_vassert(THIS_FILE, 498, false, csprintf(temporary, "no copy bitmap translation exists to copy %s to %s. (flags=%d)", bitmap_format_get_string(source->format), bitmap_format_get_string(destination->format), flags));
		}
		else
		{
			switch (translation)
			{
			case _bitmap_copy_a8r8g8b8_modulate:
			case _bitmap_copy_a8r8g8b8_modulate_blend:
				converted_color = color;
				break;
			case _bitmap_copy_a4r4g4b4_to_a8r8g8b8_modulate_blend:
				converted_color = PIXEL32_TO_PIXEL16_4444_COLOR(color);
				break;
			}

			for (y = source_bounds.y0; y < source_bounds.y1; y++)
			{
				void *source_address = bitmap_2d_address(source, source_bounds.x0, y, 0);
				void *destination_address = bitmap_2d_address(destination, adjusted_destination_point.x, y - source_bounds.y0 + adjusted_destination_point.y, 0);
				short width = rectangle2d_width(&source_bounds);

				switch (translation)
				{
				case _bitmap_copy_16bit:
					while (width-- > 0)
					{
						*(word *)destination_address = *(word *)source_address;

						source_address = offset_pointer(source_address, sizeof(word));
						destination_address = offset_pointer(destination_address, sizeof(word));
					}
					break;
				case _bitmap_copy_a1r5g5b5_to_r5g6b5:
					while (width-- > 0)
					{
						word source_pixel = *(word *)source_address;

						source_address = offset_pointer(source_address, sizeof(word));

						*(word *)destination_address = PIXEL16_1555_TO_PIXEL16_565(source_pixel);

						destination_address = offset_pointer(destination_address, sizeof(word));
					}
					break;
				case _bitmap_copy_r5g6b5_to_a1r5g5b5:
					while (width-- > 0)
					{
						word source_pixel = *(word *)source_address;

						source_address = offset_pointer(source_address, sizeof(word));

						*(word *)destination_address = PIXEL16_565_TO_PIXEL16_1555(source_pixel);

						destination_address = offset_pointer(destination_address, sizeof(word));
					}
					break;
				case _bitmap_copy_r5g6b5_to_a8r8g8b8:
					while (width-- > 0)
					{
						word source_pixel = *(word *)source_address;

						source_address = offset_pointer(source_address, sizeof(word));

						*(pixel32 *)destination_address = PIXEL16_565_TO_PIXEL32(source_pixel);

						destination_address = offset_pointer(destination_address, sizeof(pixel32));
					}
					break;
				case _bitmap_copy_a4r4g4b4_to_a8r8g8b8:
					while (width-- > 0)
					{
						word source_pixel = *(word *)source_address;

						source_address = offset_pointer(source_address, sizeof(word));

						*(pixel32 *)destination_address = PIXEL16_4444_TO_PIXEL32(source_pixel);

						source_address = offset_pointer(source_address, sizeof(pixel32));
					}
					break;
				case _bitmap_copy_a4r4g4b4_to_a8r8g8b8_blend:
					while (width-- > 0)
					{
						word pixel = *(word *)source_address;

						source_address = offset_pointer(source_address, sizeof(word));
						pixel32 source_pixel = PIXEL16_4444_TO_PIXEL32(pixel);
						byte alpha = (byte)PIXEL32_ALPHA(source_pixel);
						byte inverse_alpha = 255 - (byte)PIXEL32_ALPHA(source_pixel);

						*(pixel32 *)destination_address = PIXEL32_BLEND(source_pixel, *(pixel32 *)destination_address, alpha, inverse_alpha);

						destination_address = offset_pointer(destination_address, sizeof(pixel32));
					}
					break;
				case _bitmap_copy_a4r4g4b4_to_a8r8g8b8_modulate_blend:
					while (width-- > 0)
					{
						pixel32 source_pixel;
						byte alpha;
						byte inverse_alpha;
						word pixel = *(word *)source_address;

						source_address = offset_pointer(source_address, sizeof(word));

						source_pixel = PIXEL16_4444_MODULATE(pixel, converted_color);
						alpha = (byte)PIXEL32_ALPHA(source_pixel);
						inverse_alpha = 255 - (byte)PIXEL32_ALPHA(source_pixel);
						*(pixel32 *)destination_address = PIXEL32_BLEND(source_pixel, *(pixel32 *)destination_address, alpha, inverse_alpha);

						destination_address = offset_pointer(destination_address, sizeof(pixel32));
					}
					break;
				case _bitmap_copy_a8r8g8b8:
					while (width-- > 0)
					{
						*(pixel32 *)destination_address = *(pixel32 *)source_address;

						source_address = offset_pointer(source_address, sizeof(pixel32));
						destination_address = offset_pointer(destination_address, sizeof(pixel32));
					}
					break;
				case _bitmap_copy_a8r8g8b8_blend:
					while (width-- > 0)
					{
						pixel32 source_pixel = *(pixel32 *)source_address;

						source_address = offset_pointer(source_address, sizeof(pixel32));
						byte alpha = (byte)PIXEL32_ALPHA(source_pixel);
						byte inverse_alpha = 255 - (byte)PIXEL32_ALPHA(source_pixel);

						*(pixel32 *)destination_address = PIXEL32_BLEND(source_pixel, *(pixel32 *)destination_address, alpha, inverse_alpha);

						destination_address = offset_pointer(destination_address, sizeof(pixel32));
					}
					break;
				case _bitmap_copy_a8r8g8b8_modulate:
					while (width-- > 0)
					{
						pixel32 pixel = *(pixel32 *)source_address;

						source_address = offset_pointer(source_address, sizeof(pixel32));

						*(pixel32 *)destination_address = PIXEL32_MODULATE(pixel, converted_color);

						destination_address = offset_pointer(destination_address, sizeof(pixel32));
					}
					break;
				case _bitmap_copy_a8r8g8b8_modulate_blend:
					while (width-- > 0)
					{
						byte alpha;
						byte inverse_alpha;
						pixel32 source_pixel = *(pixel32 *)source_address;

						source_address = offset_pointer(source_address, sizeof(pixel32));

						source_pixel = PIXEL32_MODULATE(source_pixel, converted_color);
						alpha = (byte)PIXEL32_ALPHA(source_pixel);
						inverse_alpha = 255 - (byte)PIXEL32_ALPHA(source_pixel);

						*(pixel32 *)destination_address = PIXEL32_BLEND(source_pixel, *(pixel32 *)destination_address, alpha, inverse_alpha);

						destination_address = offset_pointer(destination_address, sizeof(pixel32));
					}
					break;
				case _bitmap_copy_a8r8g8b8_to_r5g6b5:
					while (width-- > 0)
					{
						pixel32 source_pixel = *(pixel32 *)source_address;

						source_address = offset_pointer(source_address, sizeof(pixel32));

						*(word *)destination_address = PIXEL32_TO_PIXEL16_565(source_pixel);

						destination_address = offset_pointer(destination_address, sizeof(word));
					}
					break;
				case _bitmap_copy_a8r8g8b8_to_a1r5g5b5:
					while (width-- > 0)
					{
						pixel32 source_pixel = *(pixel32 *)source_address;

						source_address = offset_pointer(source_address, sizeof(pixel32));

						*(word *)destination_address = PIXEL32_TO_PIXEL16_1555(source_pixel);

						destination_address = offset_pointer(destination_address, sizeof(word));
					}
					break;
				default:
					match_vassert(THIS_FILE, 699, false, NULL);
					break;
				}
			}
		}
	}

}
