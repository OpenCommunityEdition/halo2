/* ---------- headers */

#include "stdafx.h"
#include "editor_facade.h"

#include <algorithm>
#include <deque>
#include <map>

#include <boost/bind.hpp>
#include <boost/shared_ptr.hpp>

#include "main/main_game.h"
#include "math/real_math.h"
#include "networking/tools/remote_command.h"
#include "sapien/bit_vector.h"
#include "sapien/editor.h"
#include "sapien/editor_facade_interface.h"
#include "sapien/editor_save.h"
#include "sapien/editor_view_interface.h"
#include "sapien/editor_view_undo.h"
#include "sapien/editor_windows.h"
#include "sapien/field_editing_blackboard.h"
#include "sapien/field_information_extractor.h"
#include "sapien/generic_blackboard.h"
#include "sapien/item_transactions.h"
#include "sapien/node_information_facade.h"
#include "sapien/object_editing_message_board.h"
#include "scenario/scenario.h"
#include "scenario/scenario_resource_definitions.h"
#include "tag_files/files.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "tag_files/tool_files_windows.h"

/* ---------- constants */

#define THIS_FILE "editor_facade.cpp"

enum
{
	MAXIMUM_NUMBER_OF_UNDO_STATES = 100
};

/* ---------- types */

/* What is active while no node is selected. */
class null_node_info : public node_information_facade
{
public:
	virtual void reset()
	{
	}

	virtual void activate()
	{
	}

	virtual void deactivate()
	{
	}

	virtual field_information_extractor *get_field_extractor()
	{
		return NULL;
	}

	virtual selection_user_interface *get_user_interface()
	{
		return NULL;
	}

	virtual visual_node_info *get_visual_info()
	{
		return NULL;
	}

	virtual char const *get_node_name()
	{
		return NULL;
	}

	virtual long get_node_visual_type()
	{
		return NONE;
	}

	virtual unsigned long get_node_tag()
	{
		return NONE;
	}

	virtual void initialize_for_new_map()
	{
	}

	virtual void dispose_from_old_map()
	{
	}

	virtual void update_data(tag_field const *field, void const *address, void *data, bit_vector const &items)
	{
	}

	virtual long add_item()
	{
		return NONE;
	}

	virtual void set_selection(select_item_transaction const &transaction)
	{
	}

	virtual void delete_selected_items(delete_item_transaction const &transaction)
	{
	}

	virtual long get_count()
	{
		return 0;
	}

	virtual bool can_edit()
	{
		return false;
	}

	virtual bool can_display()
	{
		return false;
	}

	virtual bool should_enumerate_blocks()
	{
		return false;
	}

	virtual bool is_block()
	{
		return false;
	}
};

/* ---------- private globals */

static char const *temporary_scenario_directory = "tags\\temp_scenario";

static null_node_info null_information;

/* ---------- editor_facade */

class editor_facade :
	public editor_facade_interface,
	public property_information_interface,
	public game_view_facade_interface,
	public hierarchy_view_facade_interface
{
public:
	editor_facade() :
		multi_selection_in_progress(false)
	{
		root_information = &null_information;
		active_information = &null_information;
	}

	virtual void initialize()
	{
		scenario_initialize_resource_state(&resource_state);
	}

	virtual void dispose()
	{
		file_reference directory;

		directory_create_or_delete_contents(temporary_scenario_directory);
		file_reference_create_from_path(&directory, temporary_scenario_directory, true);
		file_delete(&directory);
		scenario_destroy_resource_state(&resource_state);
	}

	virtual void update_undo_resource_state()
	{
		scenario_save_resource_state(global_scenario_index, &resource_state);
	}

	virtual bit_vector const &get_current_selection() const
	{
		return selection;
	}

	virtual long get_current_focus_index() const
	{
		return focus_index;
	}

	virtual void set_root_node_information(node_information_facade *information)
	{
		root_information = information;
	}

	virtual void *get_active_address()
	{
		field_information_extractor *extractor = active_information->get_field_extractor();

		if (can_display && extractor)
		{
			return extractor->get_address();
		}

		return NULL;
	}

	virtual tag_field const *get_active_fields()
	{
		field_information_extractor *extractor = active_information->get_field_extractor();

		if (can_display && extractor)
		{
			return extractor->get_fields();
		}

		return NULL;
	}

	virtual long get_active_tag_index()
	{
		field_information_extractor *extractor = active_information->get_field_extractor();

		if (can_display && extractor)
		{
			return extractor->get_tag_index();
		}

		return NONE;
	}

	virtual long get_current_tag_index()
	{
		field_information_extractor *extractor = active_information->get_field_extractor();

		if (!extractor)
		{
			extractor = root_information->get_field_extractor();
		}

		if (extractor)
		{
			return extractor->get_tag_index();
		}

		return NONE;
	}

	virtual unsigned long get_current_node_tag()
	{
		if (active_information)
		{
			return active_information->get_node_tag();
		}

		return NONE;
	}

	virtual bool can_display_field_data(tag_field const *field, void const *address)
	{
		field_information_extractor *extractor = active_information->get_field_extractor();

		if (can_edit && extractor)
		{
			return extractor->can_display_field_data(field, address, selection);
		}

		return false;
	}

	virtual bool can_edit_field_data(tag_field const *field, void const *address)
	{
		field_information_extractor *extractor = active_information->get_field_extractor();

		if (can_edit && extractor)
		{
			return extractor->can_edit_field_data(field, address, selection);
		}

		return false;
	}

	virtual bool should_enumerate_blocks()
	{
		return active_information->should_enumerate_blocks();
	}

	virtual field_information_extractor *get_field_extractor()
	{
		if (active_information)
		{
			return active_information->get_field_extractor();
		}

		return NULL;
	}

	virtual tag_block_interface *resolve_block_reference(tag_block_definition const *definition)
	{
		field_information_extractor *extractor = active_information->get_field_extractor();

		if (extractor)
		{
			return extractor->resolve_block_reference(definition);
		}

		return NULL;
	}

	virtual tag_block_interface *get_block_interface() const
	{
		field_information_extractor *extractor = active_information->get_field_extractor();

		if (extractor)
		{
			return extractor->get_tag_block();
		}

		return NULL;
	}

	virtual selection_user_interface *get_user_interface()
	{
		if (active_information)
		{
			return active_information->get_user_interface();
		}

		return NULL;
	}

	virtual visual_node_info *get_visual_info()
	{
		if (active_information)
		{
			return active_information->get_visual_info();
		}

		return NULL;
	}

	virtual void dispose_from_old_map()
	{
		if (active_information)
		{
			active_information->deactivate();
		}

		if (root_information)
		{
			root_information->dispose_from_old_map();
		}

		std::for_each(views.begin(), views.end(), boost::mem_fn(&editor_view_interface::dispose_from_old_map));
	}

	virtual void synchronize_xbox_state()
	{
		if (remote_command_connected())
		{
			CString local_file_name = tag_files_get_root_directory_path() + CString("\\") + current_state->scenario_name + ".scenario";
			CString remote_file_name = tag_files_get_root_directory_path() + CString("\\") + "temp_scenario\\remote_synch.scenario";

			if (xbox_copy_file_to(local_file_name, remote_file_name, false))
			{
				remote_scenario_update();
			}
		}
	}

	virtual void reload_to_current_state(bool reload_from_disk)
	{
		if (reload_from_disk || !reload_current_undo_state())
		{
			main_game_reload_map();
		}
	}

	bool reload_current_undo_state()
	{
		bool success = false;

		if (tag_file_exists(SCENARIO_GROUP_TAG, current_state->scenario_name))
		{
			editor_set_modified(global_scenario_index, false);
			main_game_reload_map_by_name(current_state->scenario_name);
			reloading_undo_state = true;
			success = true;
		}

		return success;
	}

	virtual void remove_view(editor_view_interface *view)
	{
		views.resize(std::remove(views.begin(), views.end(), view) - views.begin());
	}

	virtual void update_data_only(tag_field const *field, void const *address, void *data)
	{
		global_field_editing_blackboard->post_message(field_editing_message(_field_editing_message_data_changed, active_information->get_field_extractor(), field, data, selection, focus_index));
		active_information->update_data(field, address, data, selection);
		editor_set_modified(get_active_tag_index(), true);
	}

	virtual void set_active_node_information(node_information_facade *information)
	{
		if (last_updated_field)
		{
			capture_undo_state();
			last_updated_field = NULL;
		}

		if (active_information)
		{
			active_information->deactivate();
		}

		information->activate();
		active_information = information;
		can_edit = active_information->can_edit();
		can_display = active_information->can_display();
		focus_index = NONE;
		selection.resize(get_current_count());
		selection.clear();

		if (!active_information->is_block())
		{
			selection.set_flag(0, true);
		}

		select_item_transaction transaction;

		transaction.focus_index = focus_index;
		transaction.current_selected_items = selection;
		active_information->set_selection(transaction);

		field_editing_descriptor field_descriptor;

		field_descriptor.extractor = active_information->get_field_extractor();
		global_field_editing_blackboard->set_descriptor(field_descriptor);

		object_edit_message_descriptor object_descriptor;

		object_descriptor.extractor = active_information->get_field_extractor();
		global_object_editing_blackboard->set_descriptor(object_descriptor);

		std::for_each(views.begin(), views.end(), boost::mem_fn(&editor_view_interface::on_active_type_changed));
	}

	virtual void add_view(editor_view_interface *view)
	{
		views.push_back(view);
	}

	virtual void update_views(tag_field const *field, void const *address, void *data)
	{
		update_data_only(field, address, data);
		std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::update, _1, selection));
		global_field_editing_blackboard->post_message(field_editing_message(_field_editing_message_views_updated, active_information->get_field_extractor(), field, data, selection, focus_index));

		if (!field || last_updated_field != field)
		{
			capture_undo_state();
			last_updated_field = field;
		}
	}

	virtual void delete_selected_items()
	{
		if (active_information->can_edit())
		{
			delete_item_transaction transaction;

			transaction.deleted_items = selection;
			active_information->delete_selected_items(transaction);
			selection.clear();
			selection.resize(active_information->get_count());
			std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::on_delete_selected_items, _1, transaction));
			global_field_editing_blackboard->post_message(field_editing_message(_field_editing_message_items_deleted, active_information->get_field_extractor(), NULL, NULL, transaction.deleted_items, NONE));
			capture_undo_state();
			last_updated_field = NULL;
		}
	}

	virtual long add_item(bool capture_undo)
	{
		long new_index = active_information->add_item();

		if (new_index != NONE)
		{
			new_item_transaction transaction;

			selection.resize(new_index + 1);
			transaction.new_index = new_index;
			std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::on_new_item, _1, transaction));

			field_editing_message message(_field_editing_message_item_added, active_information->get_field_extractor(), NULL, NULL, bit_vector(), new_index);

			global_field_editing_blackboard->post_message(message);

			if (capture_undo)
			{
				capture_undo_state();
				last_updated_field = NULL;
			}
		}

		return new_index;
	}

	virtual void invalidate_items(bit_vector const &items)
	{
		invalidate_item_transaction transaction;

		transaction.items = items;
		std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::on_invalidate_items, _1, transaction));
	}

	virtual void activate_selection()
	{
		select_item_transaction transaction;

		transaction.focus_index = focus_index;
		transaction.current_selected_items = selection;
		std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::on_activate_selection, _1, transaction));
	}

	virtual void set_selection_direct(long focus_index, bit_vector const &items)
	{
		this->focus_index = focus_index;
		selection = items;
		multi_selection_in_progress = false;

		select_item_transaction transaction;

		transaction.focus_index = focus_index;
		transaction.current_selected_items = selection;
		active_information->set_selection(transaction);
		std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::on_set_selection, _1, transaction));
	}

	virtual void reset_views(bool capture_undo)
	{
		reset_views_internal(NULL, selection, focus_index);

		if (capture_undo)
		{
			capture_undo_state();
			synchronize_xbox_state();
		}
	}

	virtual void set_selection(long index, bool ignore_modifier_keys)
	{
		set_selection_internal(index, ignore_modifier_keys ? 0 : editor_get_modifier_keys());
	}

	virtual void set_multi_selection(bit_vector const &items, bool finished, bool ignore_modifier_keys)
	{
		set_multi_selection_internal(items, finished, ignore_modifier_keys ? 0 : editor_get_modifier_keys());
	}

	virtual void initialize_for_new_map()
	{
		if (root_information)
		{
			root_information->initialize_for_new_map();
			active_information = root_information;
		}

		std::for_each(views.begin(), views.end(), boost::mem_fn(&editor_view_interface::initialize_for_new_map));

		if (reloading_undo_state)
		{
			apply_current_undo_state();
			reloading_undo_state = false;
		}
		else
		{
			initialize_undo_state();
		}
	}

	void initialize_undo_state()
	{
		directory_create_or_delete_contents(temporary_scenario_directory);
		undo_states.clear();
		redo_states.clear();
		free_file_indices.resize(MAXIMUM_NUMBER_OF_UNDO_STATES);
		free_file_indices.set();
		unknown_64 = 0;
		last_updated_field = NULL;
		current_state.reset();
		capture_undo_state();
		update_undo_resource_state();
	}

	void apply_current_undo_state()
	{
		if (current_state.get())
		{
			reset_views_internal(&current_state->undo_collection, current_state->selection, current_state->focus_index);
			editor_set_modified(global_scenario_index, true);
			tag_rename(global_scenario_index, editor_globals.options.map_name);
			scenario_restore_resource_state(global_scenario_index, &resource_state);
			synchronize_xbox_state();
		}
		else
		{
			match_vwarn(THIS_FILE, 315, false, NULL);
		}
	}

	virtual void revert_to_undo_state()
	{
		if (undo_states.size())
		{
			redo_states.push_back(current_state);
			current_state = undo_states.back();
			undo_states.pop_back();
			reload_current_undo_state();
		}
	}

	virtual void redo_last_undo_action()
	{
		if (redo_states.size())
		{
			undo_states.push_back(current_state);
			current_state = redo_states.back();
			redo_states.pop_back();
			reload_current_undo_state();
		}
	}

	virtual void save_ui_state(void **state)
	{
		facade_undo_state *ui_state = new facade_undo_state;

		ui_state->selection = selection;
		ui_state->focus_index = focus_index;
		std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::add_undo_state, _1, &ui_state->undo_collection, false));
		*state = ui_state;
	}

	virtual void restore_ui_state(void **state)
	{
		if (*state)
		{
			active_information = root_information;

			facade_undo_state *ui_state = (facade_undo_state *)*state;

			reset_views_internal(&ui_state->undo_collection, ui_state->selection, ui_state->focus_index);
			delete ui_state;
			*state = NULL;
		}
	}

	virtual void capture_undo_state()
	{
		if (!reloading_undo_state)
		{
			while (free_file_indices.first_set_flag() == NONE)
			{
				boost::shared_ptr<facade_undo_state> oldest_state = undo_states.front();

				free_file_indices.set_flag(oldest_state->file_index, true);
				undo_states.pop_front();
			}

			if (current_state.get())
			{
				undo_states.push_back(current_state);
			}

			while (redo_states.size())
			{
				boost::shared_ptr<facade_undo_state> redo_state = redo_states.back();

				free_file_indices.set_flag(redo_state->file_index, true);
				redo_states.pop_back();
			}

			current_state.reset(new facade_undo_state);
			current_state->selection = selection;
			current_state->focus_index = focus_index;
			std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::add_undo_state, _1, &current_state->undo_collection, false));
			current_state->file_index = free_file_indices.first_set_flag();
			free_file_indices.set_flag(current_state->file_index, false);
			current_state->scenario_name.Format("temp_scenario\\sapien_temp_scenario_%d", current_state->file_index);
			update_undo_resource_state();
			tag_rename(global_scenario_index, current_state->scenario_name);
			scenario_unsplit_resources(global_scenario_index);
			tag_save(global_scenario_index);
			scenario_restore_resource_state(global_scenario_index, &resource_state);
			tag_rename(global_scenario_index, editor_globals.options.map_name);
		}
	}

private:
	class editor_facade_undo_collection : public editor_view_undo_collection
	{
	public:
		virtual void add_undo_info(type_info const &view_type, boost::shared_ptr<editor_view_undo_state> undo_state)
		{
			undo_states[&view_type] = undo_state;
		}

		virtual boost::shared_ptr<editor_view_undo_state const> get_undo_info(type_info const &view_type) const
		{
			return undo_states[&view_type];
		}

	private:
		class type_info_compare
		{
		public:
			bool operator()(type_info const *a, type_info const *b) const
			{
				return a->before(*b) != 0;
			}
		};

		mutable std::map<type_info const *, boost::shared_ptr<editor_view_undo_state>, type_info_compare> undo_states;
	};

	/* A copy of the scenario on disk, and what the views showed. */
	struct facade_undo_state
	{
		CString scenario_name;
		editor_facade_undo_collection undo_collection;
		bit_vector selection;
		long focus_index;
		long file_index;
	};

	long get_current_count()
	{
		if (active_information->is_block())
		{
			return active_information->get_count();
		}

		return 1;
	}

	void reset_views_internal(editor_view_undo_collection const *undo_collection, bit_vector const &items, long index)
	{
		root_information->reset();

		bit_vector new_items(items);
		long new_index = index;

		std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::reset, _1, undo_collection));

		if (active_information && active_information->is_block())
		{
			long count = active_information->get_count();

			new_items.resize(count);
			new_index = PIN(new_index, NONE, count - 1);
			set_selection_direct(new_index, new_items);
		}
	}

	void set_selection_internal(long index, unsigned long modifier_keys)
	{
		modifier_keys &= ~FLAG(_editor_modifier_key_alt_bit);
		focus_index = index;
		multi_selection_in_progress = false;

		if (index != NONE)
		{
			switch (modifier_keys)
			{
				case 0:
					if (!selection[index])
					{
						selection.clear();
						selection.set_flag(focus_index, true);
					}
					break;

				case FLAG(_editor_modifier_key_control_bit):
				case FLAG(_editor_modifier_key_control_bit) | FLAG(_editor_modifier_key_shift_bit):
					selection.toggle_flag(index);
					break;

				case FLAG(_editor_modifier_key_shift_bit):
					selection.set_flag(index, true);
					break;
			}
		}
		else if (!modifier_keys)
		{
			selection.clear();
		}

		select_item_transaction transaction;

		transaction.focus_index = index;
		transaction.current_selected_items = selection;
		active_information->set_selection(transaction);
		std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::on_set_selection, _1, transaction));
	}

	void set_multi_selection_internal(bit_vector const &items, bool finished, unsigned long modifier_keys)
	{
		modifier_keys &= ~FLAG(_editor_modifier_key_alt_bit);

		if (!multi_selection_in_progress)
		{
			if (modifier_keys)
			{
				multi_selection_base = selection;
			}
			else
			{
				multi_selection_base.resize(selection.size());
				multi_selection_base.clear();
			}

			multi_selection_in_progress = true;
		}

		switch (modifier_keys)
		{
			case 0:
				selection = items;
				break;

			case FLAG(_editor_modifier_key_control_bit):
			case FLAG(_editor_modifier_key_control_bit) | FLAG(_editor_modifier_key_shift_bit):
				selection = multi_selection_base;
				selection ^= items;
				break;

			case FLAG(_editor_modifier_key_shift_bit):
				selection = multi_selection_base;
				selection |= items;
				break;
		}

		select_item_transaction transaction;

		transaction.focus_index = focus_index;
		transaction.current_selected_items = selection;
		active_information->set_selection(transaction);

		if (finished)
		{
			std::for_each(views.begin(), views.end(), boost::bind(&editor_view_interface::on_set_selection, _1, transaction));
			multi_selection_in_progress = false;
		}
	}

	bit_vector free_file_indices;
	std::deque<boost::shared_ptr<facade_undo_state> > undo_states;
	std::deque<boost::shared_ptr<facade_undo_state> > redo_states;
	boost::shared_ptr<facade_undo_state> current_state;
	s_scenario_split_resource_state resource_state;
	bool reloading_undo_state;
	tag_field const *last_updated_field;
	long unknown_64;
	bit_vector selection;
	bit_vector multi_selection_base;
	long focus_index;
	bool multi_selection_in_progress;
	bool can_edit;
	bool can_display;
	node_information_facade *root_information;
	node_information_facade *active_information;
	dynamic_array_wrapper<editor_view_interface *> views;
};

/* ---------- globals */

editor_facade facade;

editor_facade_interface *global_editor_facade = &facade;
property_information_interface *global_property_information = &facade;
game_view_facade_interface *global_game_view_facade = &facade;
hierarchy_view_facade_interface *global_hierarchy_facade_interface = &facade;

/* ---------- code */

unsigned long editor_get_modifier_keys(void)
{
	unsigned long modifier_keys = 0;

	SET_FLAG(modifier_keys, _editor_modifier_key_control_bit, editor_is_key_down(VK_CONTROL));
	SET_FLAG(modifier_keys, _editor_modifier_key_shift_bit, editor_is_key_down(VK_SHIFT));
	SET_FLAG(modifier_keys, _editor_modifier_key_alt_bit, editor_is_key_down(VK_MENU));

	return modifier_keys;
}
