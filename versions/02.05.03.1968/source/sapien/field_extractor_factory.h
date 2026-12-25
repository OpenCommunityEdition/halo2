#ifndef __FIELD_EXTRACTOR_FACTORY_H__
#define __FIELD_EXTRACTOR_FACTORY_H__
#pragma once

/* ---------- forward declarations */

class field_information_extractor;

/* ---------- classes */

/* Makes the field extractor of a node. */
class field_extractor_factory
{
public:
	virtual field_information_extractor *create(field_information_extractor *parent) = 0;
};

#endif // __FIELD_EXTRACTOR_FACTORY_H__
