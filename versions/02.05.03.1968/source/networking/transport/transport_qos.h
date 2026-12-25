#ifndef __TRANSPORT_QOS_H__
#define __TRANSPORT_QOS_H__
#pragma once

/* ---------- headers */

#include "networking/transport/transport.h"
#include "networking/transport/transport_security.h"

/* ---------- constants */

enum
{
	k_transport_qos_maximum_target_count = 64
};

enum e_transport_qos_type
{
	_transport_qos_type_default = 0,
	_transport_qos_type_probe_only,
	k_transport_qos_type_count
};

enum e_transport_qos_target_status
{
	_transport_qos_target_status_pending = 0,
	_transport_qos_target_status_in_progress_wait,
	_transport_qos_target_status_in_progress_partial,
	_transport_qos_target_status_unreachable,
	_transport_qos_target_status_refused,
	_transport_qos_target_status_succeeded,
	k_transport_qos_target_status_count
};

/* ---------- types */

struct s_transport_qos_target
{
	s_transport_secure_identifier id;
	s_transport_secure_key key;
	s_transport_secure_address address;
};

struct s_transport_qos_result
{
	long probes_sent;
	long probes_received;
	long ping_msec_minimum;
	long ping_msec_median;
	long bandwidth_upstream_bps;
	long bandwidth_downstream_bps;
	long data_block_size;
	void *data_block;
};

/* ---------- prototypes */

#endif // __TRANSPORT_QOS_H__
