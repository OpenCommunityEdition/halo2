#ifndef __LIGHTMAP_PROXY_H__
#define __LIGHTMAP_PROXY_H__
#pragma once

/* ---------- headers */

#include "cseries/cseries.h"
#include "math/color_math.h"
#include "tool/lightmaps/lightmap_intermediate_geometry.h"
#include "tool/lightmaps/lightmap_memory.h"

/* ---------- types */

class c_section_proxy;

/* ---------- classes */

/* Something that gets a lightmap. */
class c_lightmap_proxy
{
};

class c_structure_proxy : public c_lightmap_proxy
{
public:
	long unknown00;
	c_lightmap_vector<c_section_proxy *> m_sections;
};

/* Everything in the level that gets light. */
class c_world_proxy
{
public:
	/* the section, or the structure for a triangle that belongs to none */
	c_lightmap_proxy *get_section_proxy(long section_index)
	{
		long section_count = m_structure_proxy->m_sections.size();
		c_lightmap_proxy *proxy;

		if (section_index < section_count)
		{
			proxy = (c_lightmap_proxy *)m_structure_proxy->m_sections[section_index];
		}
		else
		{
			proxy = m_structure_proxy;
		}

		return proxy;
	}

	c_structure_proxy *m_structure_proxy;
};

#endif // __LIGHTMAP_PROXY_H__
