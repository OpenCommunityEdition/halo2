/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"
#include "math/integer_math.h"
#include "rasterizer/rasterizer_swizzle.h"
#include <xtl.h>

/* ---------- prototypes */

void bitmap_swizzle_vector3d(short dim_x, short dim_y, short dim_z, short x, short y, short z, long *const result);
void compute_swizzle_masks(short width, short height, short depth);

/* ---------- globals */

static unsigned long ax;
static unsigned long ay;
static unsigned long az;

/* ---------- public code */

void bitmap_swizzle_vector3d(
	short dim_x,
	short dim_y,
	short dim_z,
	short x,
	short y,
	short z,
	long *const result)
{
	long result_x= 0;
	long result_y= 0;
	long result_z= 0;
	short previous_bit;
	short current_bit= 0;
	short i= 1;

	do
	{
		previous_bit= current_bit;
		if (i<dim_x)
		{
			result_x|= (x&1)<<current_bit;
			x>>= 1;
			current_bit++;
		}

		if (i<dim_y)
		{
			result_y|= (y&1)<<current_bit;
			y>>= 1;
			current_bit++;
		}

		if (i<dim_z)
		{
			result_z|= (z&1)<<current_bit;
			z>>= 1;
			current_bit++;
		}
		i<<= 1;
	}
	while (previous_bit!=current_bit);

	result[0]= result_x;
	result[1]= result_y;
	result[2]= result_z;
}

short rasterizer_xbox_bitmap_size_get_max_mipmap_count(
	short width,
	short height,
	short depth,
	short bitmap_format,
	bool linear,
	short mipmap_count)
{
	short max_mipmap_count= 0;

	if (!(width&(width-1)) && !(height&(height-1)) && !(depth&(depth-1)))
	{
		if (linear)
		{
			max_mipmap_count= 0;
		}
		else if (bitmap_format_is_compressed(bitmap_format))
		{
			max_mipmap_count= floor_log2(MAX(width/4, MAX(height/4, depth)));
		}
		else
		{
			max_mipmap_count= floor_log2(MAX(width, MAX(height, depth)));
		}
	}

	return MIN(mipmap_count, max_mipmap_count);
}

/* ---------- private code */

void compute_swizzle_masks( // static, but nothing calls it yet
	short width,
	short height,
	short depth)
{
	unsigned long i= 1;
	unsigned long j= 1;
	unsigned long k;

	ax= ay= az= 0;
	do
	{
		k= 0;
		if (i<(unsigned long)width)
		{
			ax|= j;
			j<<= 1;
			k= j;
		}

		if (i<(unsigned long)height)
		{
			ay|= j;
			j<<= 1;
			k= j;
		}

		if (i<(unsigned long)depth)
		{
			az|= j;
			j<<= 1;
			k= j;
		}
		i<<= 1;
	}
	while (k);
}
