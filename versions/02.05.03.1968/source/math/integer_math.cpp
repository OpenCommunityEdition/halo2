/* ---------- headers */

#include "cseries/cseries.h"
#include "math/integer_math.h"

/* ---------- public code */

rectangle2d *set_rectangle2d(rectangle2d *rectangle, short x0, short y0, short x1, short y1)
{
	rectangle->x0 = x0;
	rectangle->y0 = y0;
	rectangle->x1 = x1;
	rectangle->y1 = y1;

	return rectangle;
}

point2d *set_point2d(point2d *point, short x, short y)
{
	point->n[0] = x;
	point->n[1] = y;
	return point;
}

point2d *offset_point2d(point2d *point, short dx, short dy)
{
	point->n[0] += dx;
	point->n[1] += dy;
	return point;
}

short rectangle2d_width(rectangle2d const *rectangle)
{
	return rectangle->x1 - rectangle->x0;
}

short rectangle2d_height(rectangle2d const *rectangle)
{
	return rectangle->y1 - rectangle->y0;
}

rectangle2d *inset_rectangle2d(rectangle2d *rectangle, short dx, short dy)
{
	rectangle->x0 += dx;
	rectangle->x1 -= dx;
	rectangle->y0 += dy;
	rectangle->y1 -= dy;
	return rectangle;
}

rectangle2d *offset_rectangle2d(rectangle2d *rectangle, short dx, short dy)
{
	rectangle->x0 += dx;
	rectangle->x1 += dx;
	rectangle->y0 += dy;
	rectangle->y1 += dy;
	return rectangle;
}

bool intersect_rectangles2d(rectangle2d const *r1, rectangle2d const *r2, rectangle2d *intersection)
{
	rectangle2d new_rectangle;
	bool intersected = false;

	new_rectangle.x0 = MAX(r1->x0, r2->x0);
	new_rectangle.x1 = MIN(r1->x1, r2->x1);
	new_rectangle.y0 = MAX(r1->y0, r2->y0);
	new_rectangle.y1 = MIN(r1->y1, r2->y1);
	if (new_rectangle.x0 < new_rectangle.x1 && new_rectangle.y0 < new_rectangle.y1)
	{
		*intersection = new_rectangle;
		intersected = true;
	}
	else
	{
		csmemset(intersection, 0, sizeof(rectangle2d));
	}

	return intersected;
}

rectangle2d *rectangle2d_hull_from_rectangles2d(rectangle2d const *r1, rectangle2d const *r2, rectangle2d *hull)
{
	hull->x0 = MIN(r1->x0, r2->x0);
	hull->x1 = MAX(r1->x1, r2->x1);
	hull->y0 = MIN(r1->y0, r2->y0);
	hull->y1 = MAX(r1->y1, r2->y1);

	return hull;
}

bool point2d_in_rectangle2d(rectangle2d const *rectangle, point2d const *point)
{
	bool inside = false;

	if (point->n[0] >= rectangle->x0 &&
		point->n[0] < rectangle->x1 &&
		point->n[1] >= rectangle->y0 &&
		point->n[1] < rectangle->y1)
	{
		inside = true;
	}

	return inside;
}

bool interior_rectangle2d(rectangle2d const *outer, rectangle2d const *inner)
{
	return inner->x0 >= outer->x0 && inner->x1 <= outer->x1 && inner->y0 >= outer->y0 && inner->y1 <= outer->y1;
}

bool equal_rectangle2d(rectangle2d const *r1, rectangle2d const *r2)
{
	return r1->x0 == r2->x0 && r1->x1 == r2->x1 && r1->y0 == r2->y0 && r1->y1 == r2->y1;
}

bool equal_point2d(point2d const *p1, point2d const *p2)
{
	return p1->n[0] == p2->n[0] && p1->n[1] == p2->n[1];
}

short floor_log2(unsigned long k)
{
	short bit_index = 0;

	if (k > 0)
	{
		unsigned long k_prime = k;

		for (bit_index = 0; k_prime != 1; k_prime >>= 1, bit_index += 1)
		{
		}
	}

	return bit_index;
}

unsigned long floor_power2(unsigned long x)
{
	unsigned long k;

	for (k = 1; k * 2 <= x; k *= 2)
	{
	}

	return k;
}

unsigned long ceiling_power2(unsigned long x)
{
	unsigned long k;

	for (k = 1; k < x; k *= 2)
	{
	}

	return k;
}

unsigned long integer_square_root(unsigned long k)
{
	unsigned long r = 0;
	unsigned long m = 0x40000000;
	unsigned long nr;

	do
	{
		nr = r + m;

		if (nr <= k)
		{
			k -= nr;
			r = nr + m;
		}

		r >>= 1;
		m >>= 2;
	} while (m != 0);

	if (k > r)
	{
		r++;
	}

	return r;
}
