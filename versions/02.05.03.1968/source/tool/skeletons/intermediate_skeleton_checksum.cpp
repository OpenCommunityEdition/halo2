/* ---------- headers */

#include "cseries/cseries.h"
#include "tool/skeletons/intermediate_skeleton.h"

/* ---------- constants */

enum
{
	HIERARCHY_CHECKSUM_CHILD_ROTATION_BITS = 2
};

/* ---------- prototypes */

static void computeHierarchyChecksumRecursive(array_template<intermediate_skeleton_node> const &nodes, long node_index, unsigned long *checksum);

/* ---------- code */

static unsigned long low_bits_mask(long bit_count)
{
	unsigned long mask = 0;

	while (bit_count-- > 0)
	{
		mask = (mask << 1) | 1;
	}

	return mask;
}

static unsigned long rotate_left(unsigned long value, long bit_count)
{
	return (value << bit_count) | ((value >> (LONG_BITS - bit_count)) & low_bits_mask(bit_count));
}

static unsigned long rotate_right(unsigned long value, long bit_count)
{
	return (value >> bit_count) | ((value & low_bits_mask(bit_count)) << (LONG_BITS - bit_count));
}

static unsigned long compute_string_checksum(char const *string)
{
	unsigned long checksum = 0;

	while (*string)
	{
		checksum = ((checksum << 1) | (checksum >> (LONG_BITS - 1))) + *string;
		string++;
	}

	return checksum;
}

static void computeHierarchyChecksumRecursive(array_template<intermediate_skeleton_node> const &nodes, long node_index, unsigned long *checksum)
{
	long child_node_index;

	*checksum = (*checksum << 1) | (*checksum >> (LONG_BITS - 1));
	*checksum += compute_string_checksum(nodes.element(node_index).name);
	*checksum = rotate_left(*checksum, HIERARCHY_CHECKSUM_CHILD_ROTATION_BITS);

	for (child_node_index = nodes.element(node_index).first_child_node_index; child_node_index != NONE; child_node_index = nodes.element(child_node_index).next_sibling_node_index)
	{
		computeHierarchyChecksumRecursive(nodes, child_node_index, checksum);
	}

	*checksum = rotate_right(*checksum, HIERARCHY_CHECKSUM_CHILD_ROTATION_BITS);
}

void intermediate_skeleton::compute_checksum()
{
	checksum = 0;
	if (nodes.count)
	{
		computeHierarchyChecksumRecursive(nodes, 0, &checksum);
	}
}
