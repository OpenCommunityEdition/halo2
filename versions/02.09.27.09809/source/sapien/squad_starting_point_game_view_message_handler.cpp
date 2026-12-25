/* ---------- headers */

#include "stdafx.h"

#include "ai/ai_scenario_definitions.h"
#include "ai/squads.h"
#include "math/real_math.h"
#include "render/render_debug.h"
#include "sapien/field_information_extractor.h"
#include "sapien/game_view_interface.h"
#include "sapien/game_view_message.h"
#include "sapien/tag_block_interface.h"
#include "scenario/scenario.h"
#include "tool/tag_block_format_element.h"
#include "toolbox/tag_helpers.h"

/* ---------- classes */

/* Writes the names of the character and of the weapon next to the starting locations of the selected squads. */
class c_squad_starting_point_name_render_game_view_message_handler : public self_registered_game_view_message_handler
{
private:
	virtual bool can_handle_type(game_view_message_descriptor const &descriptor);
	virtual void process_post(game_view_message const &message);
	virtual void cleanup_handler();

	void render_squad(game_view_interface *view, scenario *scenario, squad_definition *squad);
};

/* ---------- globals */

extern tag_block_definition squads_block;

static c_squad_starting_point_name_render_game_view_message_handler global_squad_starting_point_name_render_handler;

/* ---------- code */

bool c_squad_starting_point_name_render_game_view_message_handler::can_handle_type(game_view_message_descriptor const &descriptor)
{
	bool can_handle = false;

	if (descriptor.field_extractor)
	{
		tag_block_interface *block_interface = descriptor.field_extractor->get_tag_block();

		if (block_interface)
		{
			can_handle = block_interface->get_definition() == &squads_block || block_interface->resolve_element_reference(&squads_block);
		}
	}

	return can_handle;
}

void c_squad_starting_point_name_render_game_view_message_handler::cleanup_handler()
{
}

void c_squad_starting_point_name_render_game_view_message_handler::process_post(game_view_message const &message)
{
	if (message.type == _game_view_message_render)
	{
		tag_block_interface *block_interface = message.field_extractor->get_tag_block();

		if (block_interface->get_definition() == &squads_block)
		{
			for (long index = message.selection.first_set_flag(); index != NONE; index = message.selection.next_set_flag(index))
			{
				render_squad(message.view, global_scenario_get(), (squad_definition *)block_interface->get_element(index));
			}
		}
		else
		{
			tag_block_interface *squad_interface = block_interface->resolve_element_reference(&squads_block);

			if (squad_interface)
			{
				render_squad(message.view, global_scenario_get(), (squad_definition *)squad_interface->get_element(0));
			}
		}
	}
}

void c_squad_starting_point_name_render_game_view_message_handler::render_squad(game_view_interface *view, scenario *scenario, squad_definition *squad)
{
	tag_block_wrapper<actor_starting_location_definition> starting_locations(&squad->starting_locations);

	for (long index = 0; index < starting_locations.size(); ++index)
	{
		actor_starting_location_definition const &starting_location = starting_locations[index];
		real_point3d position;

		ai_point_get_position(&starting_location.position, &position);

		if (view->point_visible(position))
		{
			char text[256] = "";
			char name[64];

			csstrnzcat(text, format_block_element_name(global_scenario_index, &scenario->ai_character_palette, starting_location.character_palette_index == NONE ? squad->character_palette_index : starting_location.character_palette_index, name, sizeof(name)), sizeof(text));
			csstrnzcat(text, "|n", sizeof(text));
			csstrnzcat(text, format_block_element_name(global_scenario_index, &scenario->weapon_palette, starting_location.weapon_palette_index == NONE ? squad->weapon_palette_index : starting_location.weapon_palette_index, name, sizeof(name)), sizeof(text));
			render_debug_string_at_point(&position, text, global_real_argb_red);
		}
	}
}
