/* ---------- headers */

#include "stdafx.h"

#include "math/real_math.h"
#include "sapien/editor.h"
#include "sapien/editor_facade_interface.h"
#include "sapien/game_view_message.h"
#include "sapien/structure_cluster_renderer.h"
#include "scenario/scenario.h"
#include "structures/structure_bsp_definitions.h"

/* ---------- constants */

enum
{
	PVS_DEBUG_NODE_TAG = 'pvs!'
};

/* ---------- classes */

/* Shows a property of the cluster that the space bar chooses, by the color of the clusters that have it. */
class c_cluster_property_game_view_handler_base : public self_registered_game_view_message_handler
{
protected:
	virtual void process_post(game_view_message const &message);
	virtual void cleanup_handler();
	virtual void get_clusters(bit_vector &clusters) = 0;

	void render(game_view_message const &message);

	long selected_cluster_index;
};

/* Shows which clusters are potentially visible from the selected one. */
class c_pvs_debug_game_view_message_handler : public c_cluster_property_game_view_handler_base
{
private:
	virtual bool can_handle_type(game_view_message_descriptor const &descriptor);
	virtual void get_clusters(bit_vector &clusters);
};

/* ---------- globals */

static c_pvs_debug_game_view_message_handler global_pvs_debug_game_view_message_handler;

/* ---------- code */

void c_cluster_property_game_view_handler_base::cleanup_handler()
{
	reset_all_cluster_colors();
}

bool c_pvs_debug_game_view_message_handler::can_handle_type(game_view_message_descriptor const &descriptor)
{
	selected_cluster_index = NONE;

	return global_editor_facade->get_current_node_tag() == PVS_DEBUG_NODE_TAG;
}

void c_pvs_debug_game_view_message_handler::get_clusters(bit_vector &clusters)
{
	if (selected_cluster_index != NONE)
	{
		clusters.set_bits_direct(structure_bsp_get_cluster_pvs(global_structure_bsp_get(), (short)selected_cluster_index), global_structure_bsp_get()->clusters.count);
	}
	else
	{
		clusters.clear();
	}
}

void c_cluster_property_game_view_handler_base::render(game_view_message const &message)
{
	long cluster_count = global_structure_bsp_get()->clusters.count;
	array_template<real_rgb_color> colors;
	array_template<real> alphas;

	colors.resize_fill(cluster_count, 0);
	alphas.resize_fill(cluster_count, 0);
	std::fill(alphas.begin(), alphas.end(), 0.5f);

	bit_vector clusters(cluster_count);

	get_clusters(clusters);

	for (long index = 0; index < cluster_count; index++)
	{
		editor_get_palette_color(0, colors.get_element(index));

		if (clusters.get_flag(index))
		{
			real_rgb_color const &color = colors.element(index);
			real scale = alphas.element(index);
			real_rgb_color scaled_color;
			real_rgb_color cluster_color;

			scaled_color.red = scale * color.red;
			scaled_color.green = scale * color.green;
			scaled_color.blue = scale * color.blue;

			cluster_color.red = scaled_color.red * 0.8f + 0.2f;
			cluster_color.green = scaled_color.green * 0.8f + 0.2f;
			cluster_color.blue = scaled_color.blue * 0.8f + 0.2f;

			set_cluster_color(index, cluster_color);
		}
		else
		{
			reset_cluster_color(index);
		}
	}

	render_cluster_data(clusters, colors, alphas, true);
}

void c_cluster_property_game_view_handler_base::process_post(game_view_message const &message)
{
	switch (message.type)
	{
	case _game_view_message_right_button_down:
		selected_cluster_index = NONE;
		break;

	case _game_view_message_key_down:
		if (message.key == VK_SPACE)
		{
			selected_cluster_index = scenario_cluster_index_from_leaf_index(scenario_leaf_index_from_point(&message.ray_origin));
		}
		break;

	default:
		if (message.type == _game_view_message_render)
		{
			render(message);
		}
		break;
	}
}
