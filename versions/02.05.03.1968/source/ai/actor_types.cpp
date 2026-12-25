/* ---------- headers */

#include "cseries/cseries.h"
#include "ai/actor_types.h"

/* ---------- public code */

actor_type_definition *actor_type_definition_get(short actor_type);

char const *actor_type_get_name(short actor_type)
{
	actor_type_definition *definition = actor_type_definition_get(actor_type);

	return definition->name;
}
