/* ---------- headers */

#include "stdafx.h"
#include "cseries/cseries.h"
#include "guerilla/structured_resource.h"
#include "guerilla/tag_import_definitions.h"
#include "guerilla/tag_import_interfaces.h"
#include "math/real_math.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_groups.h"

#include <algorithm>
#include <deque>
#include <map>

#include <boost/bind.hpp>
#include <boost/shared_ptr.hpp>

/* ---------- types */

class simple_directory_importer;

/* a kind of tag that the tool makes from the files of a directory */
struct simple_import_definition
{
	typedef simple_directory_importer importer_type;
	typedef CString (*argument_proc)(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection);

	char const* name;
	unsigned long group_tag;
	argument_proc get_argument;
	long option_count;
	char const** options;
};

class simple_directory_importer : public importer
{
public:
	simple_directory_importer(simple_import_definition const* definition) :
		m_definition(definition),
		m_selection(0),
		m_enabled(true)
	{
	}

	virtual void save_preferences(structured_resource_node& node);
	virtual void load_preferences(structured_resource_node const& node);
	virtual void dump_parameters(char const* tag_name, unsigned long group_tag, import_parameters* parameters);
	virtual void get_options(char const* tag_name, unsigned long group_tag, boost::shared_ptr<import_options> options, bool enabled);

private:
	simple_import_definition const* m_definition;
	long m_selection;
	bool m_enabled;
};

class import_class_factory
{
public:
	virtual boost::shared_ptr<importer> create() = 0;
	virtual bool matches_tag(unsigned long group_tag) = 0;
};

template<class definition_type>
class import_class_factory_impl : public import_class_factory
{
public:
	import_class_factory_impl(definition_type const* definition) :
		m_definition(definition)
	{
	}

	virtual boost::shared_ptr<importer> create()
	{
		return boost::shared_ptr<importer>(new typename definition_type::importer_type(m_definition));
	}

	virtual bool matches_tag(unsigned long group_tag)
	{
		return m_definition->group_tag == group_tag;
	}

private:
	definition_type const* m_definition;
};

struct import_factory_list : public std::deque<boost::shared_ptr<import_class_factory> >
{
	import_factory_list()
	{
	}

	import_factory_list(import_factory_list& other)
	{
		swap(other);
	}

	import_factory_list& operator<<(boost::shared_ptr<import_class_factory> factory)
	{
		push_back(factory);

		return *this;
	}
};

/* ---------- prototypes */

CString animation_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection);
CString bitmaps_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection);
CString render_model_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection);
CString physics_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection);
CString collision_model_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection);
CString unicode_string_list_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection);

boost::shared_ptr<import_class_factory_impl<simple_import_definition> > get_factory_from_definition(simple_import_definition const& definition);

/* ---------- globals */

static char const* animation_import_options[] =
{
	"animations",
	"animations-clean"
};

simple_import_definition animation_import_definition =
{
	"animation",
	'antr',
	animation_arg_from_tag,
	NUMBEROF(animation_import_options),
	animation_import_options
};

static char const* bitmaps_import_options[] =
{
	"bitmaps",
	"bitmaps-debug"
};

simple_import_definition bitmaps_import_definition =
{
	"bitmaps",
	'bitm',
	bitmaps_arg_from_tag,
	NUMBEROF(bitmaps_import_options),
	bitmaps_import_options
};

static char const* render_model_import_options[] =
{
	"render"
};

simple_import_definition render_model_import_definition =
{
	"render_model",
	'mode',
	render_model_arg_from_tag,
	NUMBEROF(render_model_import_options),
	render_model_import_options
};

static char const* physics_import_options[] =
{
	"old-physics"
};

simple_import_definition physics_import_definition =
{
	"physics",
	'phys',
	physics_arg_from_tag,
	NUMBEROF(physics_import_options),
	physics_import_options
};

static char const* collision_model_import_options[] =
{
	"collision"
};

simple_import_definition collision_model_import_definition =
{
	"collision_model",
	'coll',
	collision_model_arg_from_tag,
	NUMBEROF(collision_model_import_options),
	collision_model_import_options
};

static char const* unicode_string_list_import_options[] =
{
	"unicode-strings"
};

simple_import_definition unicode_string_list_import_definition =
{
	"unicode_string_list",
	'ustr',
	unicode_string_list_arg_from_tag,
	NUMBEROF(unicode_string_list_import_options),
	unicode_string_list_import_options
};

import_factory_list global_import_class_list(import_factory_list()
	<< get_factory_from_definition(animation_import_definition)
	<< get_factory_from_definition(bitmaps_import_definition)
	<< get_factory_from_definition(render_model_import_definition)
	<< get_factory_from_definition(physics_import_definition)
	<< get_factory_from_definition(collision_model_import_definition)
	<< get_factory_from_definition(unicode_string_list_import_definition));

/* ---------- code */

boost::shared_ptr<import_class_factory_impl<simple_import_definition> > get_factory_from_definition(simple_import_definition const& definition)
{
	static std::map<simple_import_definition const*, boost::shared_ptr<import_class_factory_impl<simple_import_definition> > > factories;
	boost::shared_ptr<import_class_factory_impl<simple_import_definition> >& factory = factories[&definition];

	if (factory.get() == NULL)
	{
		factory.reset(new import_class_factory_impl<simple_import_definition>(&definition));
	}

	return factory;
}

bool tag_has_import_class(unsigned long group_tag)
{
	import_factory_list::iterator end = global_import_class_list.end();
	import_factory_list::iterator factory = std::find_if(global_import_class_list.begin(), end, boost::bind(&import_class_factory::matches_tag, _1, group_tag));

	return factory != end;
}

boost::shared_ptr<importer> get_import_class(unsigned long group_tag)
{
	import_factory_list::iterator end = global_import_class_list.end();
	import_factory_list::iterator factory = std::find_if(global_import_class_list.begin(), end, boost::bind(&import_class_factory::matches_tag, _1, group_tag));

	return factory != end ? (*factory)->create() : boost::shared_ptr<importer>(static_cast<importer*>(NULL));
}

CString tag_name_get_path(char const* tag_name)
{
	char const* name = tag_name_strip_path(tag_name);
	CString path;

	if (name == tag_name)
	{
		path = ".";
	}
	else
	{
		path = CString(tag_name, name - tag_name - 1);
	}

	return path;
}

void simple_directory_importer::save_preferences(structured_resource_node& node)
{
	structured_resource_node::iterator child = node.add_child(m_definition->name);

	(*child)["ENABLED"] << m_enabled;
	(*child)["SELECTION"] << m_selection;
}

void simple_directory_importer::load_preferences(structured_resource_node const& node)
{
	structured_resource_node::const_iterator child = node.get_first_child(m_definition->name);

	if (child)
	{
		(*child)["ENABLED"] >> m_enabled;
		(*child)["SELECTION"] >> m_selection;
	}
}

void simple_directory_importer::dump_parameters(char const* tag_name, unsigned long group_tag, import_parameters* parameters)
{
	if (m_enabled)
	{
		parameters->add_argument(m_definition->get_argument(m_definition, tag_name, group_tag, m_definition->option_count ? m_selection : NONE));
	}
}

void simple_directory_importer::get_options(char const* tag_name, unsigned long group_tag, boost::shared_ptr<import_options> options, bool enabled)
{
	if (!enabled)
	{
		options = options->add_option_group(_import_option_label, group_tag == m_definition->group_tag ? m_definition->name : tag_group_get(group_tag)->name, NULL, false);
		options->set_option_label(tag_name);
		m_enabled = true;
	}

	if (m_definition->option_count)
	{
		options->add_option_group(_import_option_list, m_definition->name, &m_enabled, false)->set_option_list(m_definition->options, m_definition->option_count, &m_selection);
	}
	else
	{
		options->add_option_group(_import_option_group, m_definition->name, &m_enabled, false);
	}
}

CString animation_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection)
{
	CString argument("");

	if (selection >= 0 && selection <= definition->option_count && group_tag == 'antr')
	{
		argument.Format("%s %s", definition->options[selection], (char const*)tag_name_get_path(tag_name));
	}

	return argument;
}

CString bitmaps_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection)
{
	CString argument("");

	if (selection >= 0 && selection <= definition->option_count && group_tag == 'bitm')
	{
		argument.Format("%s %s", definition->options[selection], (char const*)tag_name_get_path(tag_name));
	}

	return argument;
}

CString render_model_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection)
{
	CString argument("");

	if (selection >= 0 && selection <= definition->option_count && group_tag == 'mode')
	{
		argument.Format("%s %s", definition->options[selection], (char const*)tag_name_get_path(tag_name));
	}

	return argument;
}

CString physics_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection)
{
	CString argument("");

	if (selection >= 0 && selection <= definition->option_count && group_tag == 'phys')
	{
		argument.Format("%s %s", definition->options[selection], (char const*)tag_name_get_path(tag_name));
	}

	return argument;
}

CString collision_model_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection)
{
	CString argument("");

	if (selection >= 0 && selection <= definition->option_count && group_tag == 'coll')
	{
		argument.Format("%s %s", definition->options[selection], (char const*)tag_name_get_path(tag_name));
	}

	return argument;
}

CString unicode_string_list_arg_from_tag(simple_import_definition const* definition, char const* tag_name, unsigned long group_tag, long selection)
{
	CString argument("");

	if (selection >= 0 && selection <= definition->option_count && group_tag == 'ustr')
	{
		argument.Format("%s %s", definition->options[selection], (char const*)tag_name_get_path(tag_name));
	}

	return argument;
}
