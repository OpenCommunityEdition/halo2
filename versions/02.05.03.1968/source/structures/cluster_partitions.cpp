/* ---------- headers */

#include "cseries/cseries.h"
#include "memory/data.h"
#include "objects/reference_lists.h"
#include "structures/cluster_partitions.h"
#include "structures/structure_bsp_definitions.h"

/* ---------- prototypes */

long *cluster_partition_get_first_reference(cluster_partition const *partition, short cluster_index); // static, not matched yet

/* ---------- public code */

void cluster_partition_make_valid(cluster_partition *partition)
{
	csmemset(partition->cluster_first_data_references, NONE, MAXIMUM_CLUSTERS_PER_STRUCTURE * sizeof(long));
	data_make_valid(partition->cluster_reference_data);
	data_make_valid(partition->data_reference_data);
}

void cluster_partition_delete(cluster_partition *partition)
{
	if (partition->cluster_first_data_references != NULL)
	{
		partition->cluster_first_data_references = NULL;
	}

	if (partition->cluster_reference_data != NULL)
	{
		partition->cluster_reference_data = NULL;
	}

	if (partition->data_reference_data != NULL)
	{
		partition->data_reference_data = NULL;
	}
}

void cluster_partition_disconnect(cluster_partition *partition, long datum_index, long *first_cluster_reference)
{
	long reference_index = *first_cluster_reference;

	while (reference_index != NONE)
	{
		data_reference *reference = (data_reference *)datum_get(partition->cluster_reference_data, reference_index);
		short cluster_index = (short)reference->datum_index;
		long next_reference_index = reference->next_reference_index;

		datum_delete(partition->cluster_reference_data, reference_index);
		reference_list_remove(partition->data_reference_data, cluster_partition_get_first_reference(partition, cluster_index), datum_index);
		reference_index = next_reference_index;
	}

	*first_cluster_reference = NONE;
}

long cluster_partition_get_first_cluster(cluster_partition const *partition, long *reference_index, long first_cluster_reference)
{
	*reference_index = first_cluster_reference;
	return reference_list_get_next_datum_index(partition->cluster_reference_data, reference_index);
}

long cluster_partition_get_next_cluster(cluster_partition const *partition, long *reference_index)
{
	return reference_list_get_next_datum_index(partition->cluster_reference_data, reference_index);
}
