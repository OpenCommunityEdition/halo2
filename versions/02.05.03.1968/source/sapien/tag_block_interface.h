#ifndef __TAG_BLOCK_INTERFACE_H__
#define __TAG_BLOCK_INTERFACE_H__
#pragma once

/* ---------- types */

class bit_vector;
struct tag_block;
struct tag_block_definition;
struct tag_field;

/* What the views of the editor know about a block of the scenario. */
class tag_block_interface
{
public:
	virtual ~tag_block_interface()
	{
	}

	virtual tag_block_definition const *get_definition() const = 0;
	virtual tag_field const *get_fields() const = 0;
	virtual bool is_physical_block() const = 0;
	virtual long count() const = 0;
	virtual bool full() const = 0;
	virtual void *get_element(long index) = 0;
	virtual void delete_elements(bit_vector const &elements) = 0;
	virtual long insert_element(long index) = 0;
	virtual long duplicate_element(long index) = 0;
	virtual long add_element() = 0;
	virtual bool swap_elements(long first_index, long second_index) = 0;
	virtual bool resize(long new_count) = 0;
	virtual void remove_block_references(tag_block *block, bit_vector const &elements);
	virtual void get_element_name(long index, char *name, long maximum_length) const = 0;
	virtual bool matches_real_block(tag_block const *real_block) const = 0;
	virtual long get_real_block_index(long index, tag_block const *real_block) const = 0;

	virtual tag_block_interface *get_parent() const = 0;
	virtual tag_block_interface *resolve_block_reference(tag_block_definition const *definition);
	virtual tag_block_interface *resolve_element_reference(tag_block_definition const *definition);
	virtual tag_block_interface *get_root_block() const;
	virtual long get_tag_index() const;
	virtual void add_child_block_interface(tag_block_interface *child) = 0;
	virtual void set_sibling_block_interface(tag_block_interface *sibling) = 0;
	virtual tag_block_interface *get_child_block_interface() = 0;
	virtual tag_block_interface *get_sibling_block_interface() = 0;
	virtual bool can_edit() const;

private:
	/* Called when neither the children nor their siblings have the definition. */
	virtual tag_block_interface *resolve_block_reference_on_failure(tag_block_definition const *definition);
};

#endif // __TAG_BLOCK_INTERFACE_H__
