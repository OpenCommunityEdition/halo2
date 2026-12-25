#ifndef __NETWORK_CONNECTIVITY_MODEL_H__
#define __NETWORK_CONNECTIVITY_MODEL_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "networking/online/online_nat.h"

/* ---------- constants */

enum e_network_connectivity_model_region
{
	_network_connectivity_model_region_none = NONE,
	k_network_connectivity_model_region_count = 4,
};

enum e_network_connectivity_model_connection
{
	_network_connectivity_model_connection_none = NONE,
	_network_connectivity_model_connection_slow_dsl_open = 0,
	_network_connectivity_model_connection_fast_dsl_open,
	_network_connectivity_model_connection_cable_open,
	k_network_connectivity_model_connection_count,
};

/* ---------- prototypes */

#endif // __NETWORK_CONNECTIVITY_MODEL_H__
