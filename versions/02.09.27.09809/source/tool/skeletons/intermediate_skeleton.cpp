/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "tag_files/tag_groups.h"
#include "tool/skeletons/intermediate_skeleton.h"

#include <stdio.h>
#include <stdlib.h>

/* ---------- constants */

#define THIS_FILE ".\\skeletons\\intermediate_skeleton.cpp"

#define DUPLICATE_NODE_NAME_SUBSTRING "_dup"

enum
{
	NUMBER_OF_NODE_NAME_PREFIXES = 4,
	NUMBER_OF_NODE_NAME_POSTFIXES = 1
};

/* ---------- prototypes */

static long count_leading_underscores(char const *string);

/* ---------- globals */

char const *node_name_prefixes[NUMBER_OF_NODE_NAME_PREFIXES] =
{
	"frame",
	"bip01",
	"bone_",
	"b_"
};

char const *node_name_postfixes[NUMBER_OF_NODE_NAME_POSTFIXES] =
{
	"_atr_"
};

/* ---------- code */

intermediate_skeleton_node::intermediate_skeleton_node()
{
	name[0] = '\0';
	original_name[0] = '\0';
	prefix[0] = '\0';
	postfix[0] = '\0';
}

static long count_leading_underscores(char const *string)
{
	long index = 0;

	if (!string)
	{
		error(_error_silent, "### ERROR: null string passed to advanced_past_underscores\n");
	}
	while (string[index] && string[index] == '_')
	{
		index++;
	}

	return index;
}

void intermediate_skeleton_node::name_unify()
{
	char buffer[MAXIMUM_INTERMEDIATE_SKELETON_NODE_NAME_LENGTH];
	char *prefix_string;
	char *name_string;
	char *postfix_string;
	long index;
	bool found;

	csstrnzcpy(buffer, original_name, sizeof(buffer));
	csstrnlwr(buffer, sizeof(buffer));
	for (index = 0; buffer[index]; index++)
	{
		if (buffer[index] == ' ' || buffer[index] == '-')
		{
			buffer[index] = '_';
		}
	}

	prefix_string = &buffer[count_leading_underscores(buffer)];
	found = false;
	for (index = 0; index < NUMBER_OF_NODE_NAME_PREFIXES; index++)
	{
		if (!csstrnicmp(prefix_string, node_name_prefixes[index], strlen(node_name_prefixes[index])))
		{
			char *prefix_end = prefix_string + strlen(node_name_prefixes[index]);
			long underscore_count = count_leading_underscores(prefix_end);

			name_string = &prefix_end[underscore_count];
			if (underscore_count == 0)
			{
				prefix_end--;
				if (*prefix_end != '_')
				{
					error(_error_silent, "### ERROR: node '%s' cannot unify.  No whitespace character after prefix %s\n", original_name, node_name_prefixes[index]);
				}
			}
			*prefix_end = '\0';
			found = true;
			break;
		}
	}
	if (!found)
	{
		prefix_string = NULL;
		name_string = &buffer[count_leading_underscores(buffer)];
	}

	postfix_string = NULL;
	for (index = 0; index < NUMBER_OF_NODE_NAME_POSTFIXES; index++)
	{
		char *postfix_start = strstr(name, node_name_postfixes[index]);

		if (postfix_start)
		{
			char *postfix_end;

			*postfix_start = '\0';
			postfix_end = postfix_start + strlen(node_name_postfixes[index]);
			postfix_string = &postfix_end[count_leading_underscores(postfix_end)];
			break;
		}
	}

	prefix[0] = '\0';
	name[0] = '\0';
	postfix[0] = '\0';
	if (prefix_string)
	{
		csstrnzcpy(prefix, prefix_string, sizeof(prefix));
	}
	if (name_string)
	{
		csstrnzcpy(name, name_string, sizeof(name));
	}
	if (postfix_string)
	{
		csstrnzcpy(postfix, postfix_string, sizeof(postfix));
	}

	original_name[MAXIMUM_INTERMEDIATE_SKELETON_NODE_NAME_LENGTH - 1] = '\0';
	string_id_convert_string(original_name);
}

unsigned long intermediate_skeleton::get_checksum()
{
	return checksum;
}

bool intermediate_skeleton::sort_nodes_by_name(long const *node_index0, long const *node_index1, void const *data)
{
	array_template<intermediate_skeleton_node> const *nodes = (array_template<intermediate_skeleton_node> const *)data;
	intermediate_skeleton_node const *node0 = &nodes->elements[*node_index0];
	intermediate_skeleton_node const *node1 = &nodes->elements[*node_index1];

	return stricmp(node0->name, node1->name) > 0;
}

bool intermediate_skeleton::update_parent_index_from_child_sibling_indices()
{
	bool valid = true;
	short node_index;

	for (node_index = 0; node_index < nodes.size(); node_index++)
	{
		nodes[node_index].parent_node_index = NONE;
	}

	for (node_index = 0; node_index < nodes.size() && valid; node_index++)
	{
		intermediate_skeleton_node *node = &nodes[node_index];

		if (node->first_child_node_index != NONE)
		{
			short child_node_index = (short)node->first_child_node_index;

			if (child_node_index >= 0 && nodes.size() > child_node_index)
			{
				do
				{
					intermediate_skeleton_node *child_node = &nodes[child_node_index];

					if (child_node_index < 0 && nodes.size() <= child_node_index)
					{
						error(_error_silent, "### ERROR: node '%s' has invalid sibling node index %d : range[0,%d], node graph is invalid", child_node->name, child_node_index, nodes.size());
						valid = false;
					}
					child_node->parent_node_index = node_index;
					child_node_index = (short)child_node->next_sibling_node_index;
				}
				while (child_node_index != NONE && valid);
			}
			else
			{
				error(_error_silent, "### ERROR: node '%s' has invalid child node index %d : range[0,%d], node graph is invalid", node->name, child_node_index, nodes.size());
				valid = false;
			}
		}
	}

	return valid;
}

bool intermediate_skeleton::remove_duplicate_node_names()
{
	long node_index;
	long other_node_index;

	for (node_index = 0; node_index < nodes.count; node_index++)
	{
		intermediate_skeleton_node *node = &nodes.element(node_index);
		char *duplicate_string = strstr(node->name, DUPLICATE_NODE_NAME_SUBSTRING);

		if (duplicate_string)
		{
			duplicate_string += strlen(DUPLICATE_NODE_NAME_SUBSTRING);
			if (atoi(duplicate_string))
			{
				error(_error_silent, "### ERROR: node name %s because substring _dup# are not supported", node->name);
				return false;
			}
		}
	}

	for (node_index = 0; node_index < nodes.count; node_index++)
	{
		intermediate_skeleton_node *node = &nodes[node_index];
		long duplicate_count = 1;

		for (other_node_index = node_index + 1; other_node_index < nodes.count; other_node_index++)
		{
			intermediate_skeleton_node *other_node = &nodes.element(other_node_index);

			if (!strcmp(node->name, other_node->name))
			{
				char duplicate_name[MAXIMUM_INTERMEDIATE_SKELETON_NODE_NAME_LENGTH];

				error(_error_silent, "### WARNING: duplicate#%d of node name %s\n", duplicate_count, node->name);
				csnzprintf(duplicate_name, sizeof(duplicate_name), "_dup%d", duplicate_count++);
				csstrnzcat(other_node->name, duplicate_name, sizeof(other_node->name));
			}
		}
	}

	return true;
}

bool intermediate_skeleton::find_root_node(long *out_root_node_index)
{
	long root_index = NONE;
	bool valid = true;
	unsigned long node_index;

	if (!out_root_node_index)
	{
		error(_error_silent, "### ERROR: intermediate_skeleton::find_root_node requires a non-null out_root_node_index parameter\n");
		return false;
	}

	for (node_index = 0; node_index < nodes.size(); node_index++)
	{
		intermediate_skeleton_node *node = &nodes[node_index];

		if (node->parent_node_index == NONE)
		{
			if (root_index == NONE)
			{
				root_index = node_index;
				if (node->next_sibling_node_index != NONE)
				{
					error(_error_silent, "### ERROR: root node '%s' has a sibling '%s', node graph is invalid", node->name, nodes[node->next_sibling_node_index].name);
					valid = false;
					break;
				}
			}
			else
			{
				error(_error_silent, "### ERROR: node graph has two roots at '%s' and '%s', node graph is invalid", node->name, nodes[root_index].name);
				valid = false;
				break;
			}
		}
	}

	if (root_index == NONE)
	{
		error(_error_silent, "### ERROR: node graph has no root, node graph is invalid");
		valid = false;
	}
	*out_root_node_index = root_index;

	return valid;
}

void intermediate_skeleton::assert_validity(bool sorted) const
{
	long node_index;

	for (node_index = 0; node_index < nodes.size(); node_index++)
	{
		intermediate_skeleton_node const *node = &nodes.element(node_index);

		if (node->parent_node_index != NONE)
		{
			long child_node_index = nodes.element(node->parent_node_index).first_child_node_index;
			bool found = false;

			if (sorted)
			{
				match_assert(THIS_FILE, 427, node->parent_node_index < node_index);
			}
			while (child_node_index != NONE)
			{
				if (child_node_index == node_index)
				{
					found = true;
				}
				child_node_index = nodes.element(child_node_index).next_sibling_node_index;
			}
			match_assert(THIS_FILE, 441, found);
		}

		if (node->first_child_node_index != NONE)
		{
			match_assert(THIS_FILE, 447, nodes.element(node->first_child_node_index).parent_node_index == node_index);
			if (sorted)
			{
				match_assert(THIS_FILE, 452, node->first_child_node_index > node_index);
			}
		}

		if (node->next_sibling_node_index != NONE)
		{
			match_assert(THIS_FILE, 459, nodes.element(node->next_sibling_node_index).parent_node_index == node->parent_node_index);
			if (sorted)
			{
				match_assert(THIS_FILE, 465, stricmp(node->name, nodes.elements[node->next_sibling_node_index].name) <= 0);
				match_assert(THIS_FILE, 468, node->next_sibling_node_index > node_index);
			}
		}
	}
}

bool intermediate_skeleton::fix_clavicle_parenting()
{
	long spine_node_index = NONE;
	intermediate_skeleton_node *first_clavicle_node = NULL;
	intermediate_skeleton_node *second_clavicle_node = NULL;
	bool fix_parents;
	unsigned long node_index;

	for (node_index = 0; node_index < nodes.size(); node_index++)
	{
		if (strstr(nodes[node_index].name, "spine1"))
		{
			spine_node_index = node_index;
			break;
		}
	}

	for (node_index = 0; node_index < nodes.size(); node_index++)
	{
		intermediate_skeleton_node *node = &nodes[node_index];

		if (strstr(node->name, "clavicle"))
		{
			first_clavicle_node = node;
			break;
		}
	}
	for (node_index++; node_index < nodes.size(); node_index++)
	{
		intermediate_skeleton_node *node = &nodes[node_index];

		if (strstr(node->name, "clavicle"))
		{
			second_clavicle_node = node;
			break;
		}
	}

	fix_parents = spine_node_index != NONE && first_clavicle_node && second_clavicle_node;
	if (fix_parents)
	{
		fix_parents = first_clavicle_node->parent_node_index != spine_node_index || second_clavicle_node->parent_node_index != spine_node_index;
	}
	if (fix_parents)
	{
		first_clavicle_node->parent_node_index = spine_node_index;
		second_clavicle_node->parent_node_index = spine_node_index;
	}

	return fix_parents;
}

bool intermediate_skeleton::fix_thigh_parenting()
{
	long pelvis_node_index = NONE;
	intermediate_skeleton_node *first_thigh_node = NULL;
	intermediate_skeleton_node *second_thigh_node = NULL;
	bool fix_parents;
	unsigned long node_index;

	for (node_index = 0; node_index < nodes.size(); node_index++)
	{
		if (strstr(nodes[node_index].name, "pelvis"))
		{
			pelvis_node_index = node_index;
			break;
		}
	}

	for (node_index = 0; node_index < nodes.size(); node_index++)
	{
		intermediate_skeleton_node *node = &nodes[node_index];

		if (strstr(node->name, "thigh"))
		{
			first_thigh_node = node;
			break;
		}
	}
	for (node_index++; node_index < nodes.size(); node_index++)
	{
		intermediate_skeleton_node *node = &nodes[node_index];

		if (strstr(node->name, "thigh"))
		{
			second_thigh_node = node;
			break;
		}
	}

	fix_parents = pelvis_node_index != NONE && first_thigh_node && second_thigh_node;
	if (fix_parents)
	{
		fix_parents = first_thigh_node->parent_node_index != pelvis_node_index || second_thigh_node->parent_node_index != pelvis_node_index;
	}
	if (fix_parents)
	{
		first_thigh_node->parent_node_index = pelvis_node_index;
		second_thigh_node->parent_node_index = pelvis_node_index;
	}

	return fix_parents;
}

intermediate_skeleton::intermediate_skeleton()
{
	checksum = 0;
	created = false;
	root_node_index = NONE;
}

bool intermediate_skeleton::update_child_sibling_indices_from_parent_index()
{
	array_template<long> last_child_node_indices;
	unsigned long node_index;

	last_child_node_indices.resize(nodes.size());
	for (node_index = 0; node_index < nodes.size(); node_index++)
	{
		intermediate_skeleton_node *node;

		last_child_node_indices[node_index] = NONE;
		node = &nodes[node_index];
		node->first_child_node_index = NONE;
		node->next_sibling_node_index = NONE;
	}

	for (node_index = 0; node_index < nodes.size(); node_index++)
	{
		intermediate_skeleton_node *node = &nodes[node_index];

		if (node->parent_node_index != NONE)
		{
			if (last_child_node_indices[node->parent_node_index] == NONE)
			{
				intermediate_skeleton_node *parent_node = &nodes[node->parent_node_index];

				parent_node->first_child_node_index = node_index;
			}
			else
			{
				intermediate_skeleton_node *last_child_node = &nodes[last_child_node_indices[node->parent_node_index]];

				last_child_node->next_sibling_node_index = node_index;
			}
			last_child_node_indices[node->parent_node_index] = node_index;
		}
	}

	return true;
}

bool intermediate_skeleton::process_sorted_order()
{
	if (!created)
	{
		error(_error_silent, "### ERROR intermediate_skeleton not created yet!\n");
		return false;
	}

	assert_validity(false);
	sorted_to_original_indices.resize(nodes.size());
	original_to_sorted_indices.resize(nodes.size());

	/* breadth first, the children of a node by name */
	array_template<long> node_queue;
	unsigned long node_index = 0;

	node_queue.new_element() = root_node_index;
	for (; node_index < nodes.size(); node_index++)
	{
		match_vassert(THIS_FILE, 502, node_queue.size()>node_index, "INVALID NODE STRUCTURE");

		long original_node_index = node_queue.element(node_index);
		intermediate_skeleton_node *node = &nodes[original_node_index];

		sorted_to_original_indices.element(node_index) = original_node_index;
		original_to_sorted_indices.element(original_node_index) = node_index;
		if (node->first_child_node_index != NONE)
		{
			array_template<long> child_node_indices;

			child_node_indices.new_element() = node->first_child_node_index;
			node = &nodes[node->first_child_node_index];
			while (node->next_sibling_node_index != NONE)
			{
				child_node_indices.new_element() = node->next_sibling_node_index;
				node = &nodes[node->next_sibling_node_index];
			}
			child_node_indices.sort(sort_nodes_by_name, &nodes);
			node_queue.append(&child_node_indices);
		}
	}

	array_template<intermediate_skeleton_node> sorted_nodes;

	sorted_nodes.resize(nodes.size());
	for (unsigned long node_index = 0; node_index < nodes.size(); node_index++)
	{
		intermediate_skeleton_node const *original_node = &nodes.element(sorted_to_original_indices[node_index]);
		intermediate_skeleton_node *sorted_node = &sorted_nodes.element(node_index);

		*sorted_node = *original_node;
		sorted_node->parent_node_index = sorted_node->parent_node_index == NONE ? NONE : original_to_sorted_indices.element(sorted_node->parent_node_index);
		sorted_node->first_child_node_index = sorted_node->first_child_node_index == NONE ? NONE : original_to_sorted_indices.element(sorted_node->first_child_node_index);
		sorted_node->next_sibling_node_index = sorted_node->next_sibling_node_index == NONE ? NONE : original_to_sorted_indices.element(sorted_node->next_sibling_node_index);
	}
	csmemcpy(nodes.elements, sorted_nodes.elements, nodes.element_size * nodes.size());

	update_child_sibling_indices_from_parent_index();
	assert_validity(true);
	compute_checksum();

	return true;
}
