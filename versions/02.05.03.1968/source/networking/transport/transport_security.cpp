/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/transport/transport.h"
#include "networking/transport/transport_security.h"

/* ---------- constants */

enum
{
	k_meg = 1024 * 1024,
	k_transport_secure_identifier_length = 8,
	k_transport_secure_key_length = 16,
	k_transport_secure_address_length = 36,
	k_transport_unique_identifier_length = 6,
	k_transport_secure_key_slot_count = 8,
};

/* ---------- types */

struct s_transport_security_key
{
	bool active;
	bool generated_locally;
	long key_platform;
	s_transport_secure_identifier key_id;
	s_transport_secure_key key;
};

struct s_transport_security_globals
{
	bool initialized;
	bool local_address_resolved;
	bool local_address_valid;
	s_transport_secure_address local_secure_address;
	transport_address local_insecure_address;
	s_transport_unique_identifier local_unique_identifier;
	s_transport_security_key keys[k_transport_secure_key_slot_count];
};

/* ---------- globals */

static s_transport_security_globals transport_security_globals;

/* ---------- code */

bool transport_secure_address_pending(
	void)
{
	return !transport_security_globals.local_address_resolved;
}
