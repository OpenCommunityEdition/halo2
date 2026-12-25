/* ---------- headers */

#include "cseries/cseries.h"

#include <map>
#include <set>

/* ---------- types */

/* Who wants to know when a tag changes. */
struct tag_notify_proxy
{
	void (*notify)(long tag_index, void *user_data);
	void *user_data;
};

/* ---------- globals */

std::map<long, long> tag_reference_count_map;
std::map<long, long> tag_weak_reference_count_map;
std::set<long> modified_tag_set;
std::multimap<long, tag_notify_proxy> tag_notify_map;
