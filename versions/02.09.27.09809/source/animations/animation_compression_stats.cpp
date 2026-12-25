/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/cseries_errors.h"
#include "animations/animation_compression_stats.h"
#include "animations/animation_compute_orientations.h"
#include "animations/animation_data.h"
#include "animations/animation_definitions.h"
#include "animations/codecs/animation_codecs.h"
#include "animations/codecs/compression_tools.h"
#include "animations/codecs/uncompressed_static_data_codec.h"
#include "cache/cache_files.h"
#include "math/integer_math.h"
#include "math/real_math.h"
#include "tag_files/files.h"
#include "tag_files/tag_field_values.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#undef THIS_FILE
#define THIS_FILE "\\halo2\\source\\animations\\animation_compression_stats.cpp"

/* ---------- types */

struct s_component_statistics
{
	long node_count;
	long frame_count;
	long key_count;
};

struct s_animation_statistics
{
	long total_size;
	long uncompressed_size;
	long frame_count;
	long movement_size;
	long pill_offset_size;
	long static_flags_size;
	long static_size;
	s_component_statistics static_components[k_total_orientation_components];
	long animated_flags_size;
	long animated_size;
	s_component_statistics animated_components[k_total_orientation_components];
	long codec;
	real compression_rate;
};

struct s_value_range
{
	real minimum;
	real maximum;
	real average;
};

struct s_codec_statistics
{
	long animation_count;
	s_value_range error;
	s_value_range rate;
	s_value_range score;
	s_animation_statistics totals;
};

/* ---------- globals */

extern c_codec_description g_codec_descriptions[k_total_animation_codecs];

static s_codec_statistics g_codec_statistics[k_total_animation_codecs];
static s_animation_statistics g_total_statistics;
static long g_total_graphs;
static long g_total_nodes;
static long g_total_animations;
static long g_total_graph_size;

/* ---------- code */

void animation_compression_log_begin(char const *name)
{
}

void animation_compression_log_end()
{
}

void animation_compression_log_printf(char const *format, ...)
{
}

void animation_compression_log_animation(c_model_animation_graph const *graph, c_model_animation const *animation)
{
}

static void write_column_names(s_file_reference *file, char const *name)
{
	file_printf(file, "% 100s", name);
	file_printf(file, " % 8s", "bytes");
	file_printf(file, " % 8s", "frames");
	file_printf(file, " % 8s", "movement");
	file_printf(file, " % 8s", "pill");
	file_printf(file, " % 12s", "static_flags");
	file_printf(file, " % 12s", "static_bytes");
	file_printf(file, " static_rot<%8s, %8s>", "nodes", "keys");
	file_printf(file, " static_trs<%8s, %8s>", "nodes", "keys");
	file_printf(file, " static_scl<%8s, %8s>", "nodes", "keys");
	file_printf(file, " % 9s", "ani_flags");
	file_printf(file, " % 9s", "ani_bytes");
	file_printf(file, " ani_rot<%8s, %8s>", "nodes", "keys");
	file_printf(file, " ani_trs<%8s, %8s>", "nodes", "keys");
	file_printf(file, " ani_scl<%8s, %8s>", "nodes", "keys");
	file_printf(file, " % 9s", "ani_codec");
	file_printf(file, " % 9s", "ani_rate");
	file_printf(file, "\r\n");
}

static void write_separator(s_file_reference *file)
{
	file_printf(file, "% 100s", " ");
	file_printf(file, " % 8s", "----");
	file_printf(file, " % 8s", "------");
	file_printf(file, " % 8s", "--------");
	file_printf(file, " % 8s", "----");
	file_printf(file, " % 12s", "-----");
	file_printf(file, " % 12s", "-----");
	file_printf(file, "     %8s  %8s ", "----", "----");
	file_printf(file, "     %8s  %8s ", "----", "----");
	file_printf(file, "     %8s  %8s ", "----", "----");
	file_printf(file, " % 9s", "-----");
	file_printf(file, " % 9s", "-----");
	file_printf(file, "     %8s  %8s ", "----", "----");
	file_printf(file, "     %8s  %8s ", "----", "----");
	file_printf(file, "     %8s  %8s ", "----", "----");
	file_printf(file, " % 9s", "-----");
	file_printf(file, " % 9s", "----");
	file_printf(file, "\r\n");
}

static void write_statistics(s_file_reference *file, char const *name, s_animation_statistics const *statistics)
{
	file_printf(file, "% 100s", name);
	file_printf(file, " % 8d", statistics->total_size);
	file_printf(file, " % 8d", statistics->frame_count);
	file_printf(file, " % 8d", statistics->movement_size);
	file_printf(file, " % 8d", statistics->pill_offset_size);
	file_printf(file, " % 12d", statistics->static_flags_size);
	file_printf(file, " % 12d", statistics->static_size);
	file_printf(file, " static_rot<%8d, %8d>", statistics->static_components[_orientation_component_rotation].node_count, statistics->static_components[_orientation_component_rotation].key_count);
	file_printf(file, " static_trs<%8d, %8d>", statistics->static_components[_orientation_component_translation].node_count, statistics->static_components[_orientation_component_translation].key_count);
	file_printf(file, " static_scl<%8d, %8d>", statistics->static_components[_orientation_component_scale].node_count, statistics->static_components[_orientation_component_scale].key_count);
	file_printf(file, " % 9d", statistics->animated_flags_size);
	file_printf(file, " % 9d", statistics->animated_size);
	file_printf(file, " ani_rot<%8d, %8d>", statistics->animated_components[_orientation_component_rotation].node_count, statistics->animated_components[_orientation_component_rotation].key_count);
	file_printf(file, " ani_trs<%8d, %8d>", statistics->animated_components[_orientation_component_translation].node_count, statistics->animated_components[_orientation_component_translation].key_count);
	file_printf(file, " ani_scl<%8d, %8d>", statistics->animated_components[_orientation_component_scale].node_count, statistics->animated_components[_orientation_component_scale].key_count);
	file_printf(file, " % 9d", statistics->codec);
	file_printf(file, " % 2.02f", statistics->compression_rate);
	file_printf(file, "\r\n");
}

__forceinline static void set_static_component_statistics(s_component_statistics *component, unsigned long const *node_flags, long node_count)
{
	long static_node_count = node_flags ? bit_vector_count_bits(node_flags, node_count) : 0;

	component->node_count = static_node_count;
	component->frame_count = static_node_count;
	component->key_count = static_node_count;
}

/* each node has the number of its keys in the low bits of a packed long */
__forceinline static long count_keys(s_animation_codec_header const *header, long packed_data_offset, long node_count)
{
	unsigned long const *key_data = (unsigned long const *)((byte const *)header + packed_data_offset);
	long key_count = 0;

	for (long node_index = 0; node_index < node_count; node_index++)
	{
		key_count += key_data[node_index] & MASK(KEYFRAME_KEY_COUNT_BITS);
	}

	return key_count;
}

__forceinline static void add_to_range(s_value_range *range, real value, bool first)
{
	if (first)
	{
		range->minimum = value;
		range->maximum = value;
	}
	else
	{
		range->minimum = MIN(range->minimum, value);
		range->maximum = MAX(range->maximum, value);
	}

	range->average += value;
}

__forceinline static void add_statistics(s_animation_statistics *totals, s_animation_statistics const *statistics)
{
	totals->compression_rate += statistics->compression_rate;
	totals->total_size += statistics->total_size;
	totals->frame_count += statistics->frame_count;
	totals->movement_size += statistics->movement_size;
	totals->pill_offset_size += statistics->pill_offset_size;
	totals->static_flags_size += statistics->static_flags_size;
	totals->static_size += statistics->static_size;
	totals->animated_flags_size += statistics->animated_flags_size;
	totals->animated_size += statistics->animated_size;

	for (long component = 0; component < k_total_orientation_components; component++)
	{
		totals->static_components[component].node_count += statistics->static_components[component].node_count;
		totals->static_components[component].frame_count += statistics->static_components[component].frame_count;
		totals->static_components[component].key_count += statistics->static_components[component].key_count;
		totals->animated_components[component].node_count += statistics->animated_components[component].node_count;
		totals->animated_components[component].frame_count += statistics->animated_components[component].frame_count;
		totals->animated_components[component].key_count += statistics->animated_components[component].key_count;
	}
}

static void write_graph_statistics(s_file_reference *file, long graph_index)
{
	if (graph_index != NONE)
	{
		c_model_animation_graph const *graph = c_model_animation_graph::get(graph_index);
		long animation_count = graph->get_animation_count();
		long node_count = graph->get_node_count();
		s_animation_statistics graph_totals;

		file_printf(file, "% 100s SIZE:%8d  NODES:%8d  ANIMATIONS:%8d\r\n", tag_get_name(graph_index), tag_size(graph_index), node_count, animation_count);
		g_total_graphs++;
		g_total_graph_size += tag_size(graph_index);
		g_total_nodes += node_count;
		g_total_animations += animation_count;
		write_column_names(file, "ANIMATION");
		csmemset(&graph_totals, 0, sizeof(graph_totals));

		for (long animation_index = 0; animation_index < animation_count; animation_index++)
		{
			c_model_animation const *animation = graph->get_local_animation(animation_index);
			c_animation_data animation_data;
			s_animation_statistics statistics;
			long codec = _no_compression_codec;

			animation->get_local_animation_data(&animation_data);
			csmemset(&statistics, 0, sizeof(statistics));
			statistics.total_size = animation->animation_tag_data.size;
			statistics.uncompressed_size = animation->get_uncompressed_data_size();
			statistics.frame_count = animation->frame_count;
			statistics.movement_size = animation->get_movement_data_size();
			statistics.pill_offset_size = animation->get_pill_offset_data_size();
			statistics.static_flags_size = animation->get_static_node_flags_data_size();
			statistics.static_size = animation->get_default_data_size();
			statistics.animated_flags_size = animation->get_animated_node_flags_data_size();
			statistics.animated_size = animation->get_compressed_data_size();

			if (animation->data_sizes.contains_static_node_flags_data())
			{
				set_static_component_statistics(&statistics.static_components[_orientation_component_rotation], animation_data.get_static_rotation_flags(), node_count);
				set_static_component_statistics(&statistics.static_components[_orientation_component_translation], animation_data.get_static_translation_flags(), node_count);
				set_static_component_statistics(&statistics.static_components[_orientation_component_scale], animation_data.get_static_scale_flags(), node_count);
			}

			if (animation->contains_compressed_data())
			{
				s_animation_codec_header const *compressed_data_header = (s_animation_codec_header const *)animation_data.get_compressed_data();
				s_component_statistics *components = statistics.animated_components;

				match_assert(THIS_FILE, 547, compressed_data_header->compression_type>=0 && compressed_data_header->compression_type<k_total_animation_codecs);

				codec = compressed_data_header->compression_type;
				statistics.codec = codec;
				statistics.compression_rate = compressed_data_header->compression_rate;
				components[_orientation_component_rotation].node_count = compressed_data_header->total_rotated_nodes;
				components[_orientation_component_translation].node_count = compressed_data_header->total_translated_nodes;
				components[_orientation_component_scale].node_count = compressed_data_header->total_scaled_nodes;

				for (long component = 0; component < k_total_orientation_components; component++)
				{
					components[component].frame_count = components[component].node_count * animation->frame_count;
					components[component].key_count = components[component].frame_count;
				}

				if (g_codec_descriptions[codec].type == k_small_key_frame_codec || g_codec_descriptions[codec].type == k_large_key_frame_codec)
				{
					components[_orientation_component_rotation].key_count = count_keys(compressed_data_header, sizeof(s_keyframe_codec_header), compressed_data_header->total_rotated_nodes);
					components[_orientation_component_translation].key_count = count_keys(compressed_data_header, compressed_data_header->translation_offset, compressed_data_header->total_translated_nodes);
					components[_orientation_component_scale].key_count = count_keys(compressed_data_header, compressed_data_header->scale_offset, compressed_data_header->total_scaled_nodes);
				}

				{
					real score = compute_codec_score(compressed_data_header->error_value, compressed_data_header->compression_rate);
					s_codec_statistics *codec_statistics = &g_codec_statistics[codec];
					bool first = codec_statistics->animation_count == 1;

					add_to_range(&codec_statistics->error, compressed_data_header->error_value, first);
					add_to_range(&codec_statistics->rate, compressed_data_header->compression_rate, first);
					add_to_range(&codec_statistics->score, score, first);
				}
			}

			g_codec_statistics[codec].animation_count++;
			add_statistics(&g_codec_statistics[codec].totals, &statistics);
			write_statistics(file, string_id_get_string_const(animation->name), &statistics);
			add_statistics(&g_total_statistics, &statistics);
			add_statistics(&graph_totals, &statistics);
		}

		if (animation_count)
		{
			graph_totals.compression_rate /= animation_count;
		}

		write_separator(file);
		write_statistics(file, "GRAPH TOTALS", &graph_totals);
		file_printf(file, "\r\n");
	}
}

static void write_static_data(c_model_animation_graph const *graph, c_model_animation const *animation, s_file_reference *file, char const *prefix)
{
	if (animation->data_sizes.contains_default_data())
	{
		c_animation_data animation_data;
		real_orientation orientation;
		long node_index;

		animation->get_local_animation_data(&animation_data);
		g_settings.data_header = (s_animation_codec_header const *)animation_data.get_default_data();
		g_settings.frame_index_a = 0;
		g_settings.frame_index_b = 0;
		g_settings.subframe_time = 0.0f;
		g_workspace.output = &orientation;
		g_workspace.rotation_node_index = 0;
		g_workspace.translation_node_index = 0;
		g_workspace.scale_node_index = 0;

		if (prefix)
		{
			file_printf(file, prefix);
		}

		file_printf(file, "static rotation data\r\n");

		for (node_index = 0; node_index < animation->node_count; node_index++)
		{
			if (BIT_VECTOR_TEST_FLAG(animation_data.get_static_rotation_flags(), node_index))
			{
				if (prefix)
				{
					file_printf(file, prefix);
				}

				file_printf(file, " node %2i %24s ", node_index, string_id_get_string_const(graph->get_node(node_index)->name));
				c_uncompressed_static_data_codec::decompress_rotation();
				g_workspace.rotation_node_index++;
				file_printf(file, " i:%-4.04f j:%-4.04f k:%-4.04f w:%-4.04f\r\n", orientation.rotation.v.i, orientation.rotation.v.j, orientation.rotation.v.k, orientation.rotation.w);
			}
		}

		if (prefix)
		{
			file_printf(file, prefix);
		}

		file_printf(file, "static translation data\r\n");

		for (node_index = 0; node_index < animation->node_count; node_index++)
		{
			if (BIT_VECTOR_TEST_FLAG(animation_data.get_static_translation_flags(), node_index))
			{
				if (prefix)
				{
					file_printf(file, prefix);
				}

				file_printf(file, " node %2i %24s ", node_index, string_id_get_string_const(graph->get_node(node_index)->name));
				c_uncompressed_static_data_codec::decompress_translation();
				g_workspace.translation_node_index++;
				file_printf(file, " x:%-4.04f y:%-4.04f z:%-4.04f\r\n", orientation.translation.x, orientation.translation.y, orientation.translation.z);
			}
		}

		if (prefix)
		{
			file_printf(file, prefix);
		}

		file_printf(file, "static scale data\r\n");

		for (node_index = 0; node_index < animation->node_count; node_index++)
		{
			if (BIT_VECTOR_TEST_FLAG(animation_data.get_static_scale_flags(), node_index))
			{
				if (prefix)
				{
					file_printf(file, prefix);
				}

				file_printf(file, " node %2i %24s ", node_index, string_id_get_string_const(graph->get_node(node_index)->name));
				c_uncompressed_static_data_codec::decompress_scale();
				g_workspace.scale_node_index++;
				file_printf(file, " s:%-4.04f \r\n", orientation.scale);
			}
		}
	}
}

/* a line for each node, with an X for each frame that is a key */
template<typename t_time>
__forceinline static void write_component_keys(s_file_reference *file, char const *prefix, c_model_animation_graph const *graph, c_model_animation const *animation, char const *title, unsigned long const *node_flags, s_animation_codec_header const *header, long packed_data_offset, long time_offset)
{
	unsigned long const *key_data = (unsigned long const *)((byte const *)header + packed_data_offset);
	long component_node_index = 0;

	if (prefix)
	{
		file_printf(file, prefix);
	}

	file_printf(file, title);

	for (long node_index = 0; node_index < animation->node_count; node_index++)
	{
		if (BIT_VECTOR_TEST_FLAG(node_flags, node_index))
		{
			unsigned long packed_data = key_data[component_node_index++];
			t_time const *key_times = (t_time const *)((byte const *)header + time_offset) + (packed_data >> KEYFRAME_KEY_COUNT_BITS);
			long key_count = packed_data & MASK(KEYFRAME_KEY_COUNT_BITS);

			if (prefix)
			{
				file_printf(file, prefix);
			}

			file_printf(file, " node %2i %24s {", node_index, string_id_get_string_const(graph->get_node(node_index)->name));

			for (long frame_index = 0; frame_index < animation->frame_count; frame_index++)
			{
				if (key_times[find_key_index<t_time>(key_times, key_count, frame_index)] == frame_index)
				{
					file_printf(file, "X");
				}
				else
				{
					file_printf(file, "-");
				}
			}

			file_printf(file, "}\r\n");
		}
	}
}

template<typename t_time>
static void write_keys(c_model_animation_graph const *graph, c_model_animation const *animation, s_animation_codec_header const *header, s_file_reference *file, char const *prefix)
{
	s_keyframe_codec_header const *keyframe_header = (s_keyframe_codec_header const *)header;
	c_animation_data animation_data;

	animation->get_local_animation_data(&animation_data);
	write_component_keys<t_time>(file, prefix, graph, animation, "rotation keys\r\n", animation_data.get_animated_rotation_flags(), header, sizeof(s_keyframe_codec_header), keyframe_header->rotation_key_time_offset);
	write_component_keys<t_time>(file, prefix, graph, animation, "translation keys\r\n", animation_data.get_animated_translation_flags(), header, header->translation_offset, keyframe_header->translation_key_time_offset);
	write_component_keys<t_time>(file, prefix, graph, animation, "scale keys\r\n", animation_data.get_animated_scale_flags(), header, header->scale_offset, keyframe_header->scale_key_time_offset);
}

static void write_animation_data(c_model_animation_graph const *graph, c_model_animation const *animation, s_animation_codec_header const *header, s_file_reference *file, char const *prefix)
{
	if (animation && header && file)
	{
		c_codec_description const *description = &g_codec_descriptions[header->compression_type];

		if (description->type == k_large_key_frame_codec || description->type == k_small_key_frame_codec)
		{
			switch (description->time_value)
			{
			case k_keyframe_time_byte:
				write_keys<byte>(graph, animation, header, file, prefix);
				break;
			case k_keyframe_time_word:
				write_keys<word>(graph, animation, header, file, prefix);
				break;
			}
		}
	}

	if (animation && file)
	{
		write_static_data(graph, animation, file, prefix);
	}
}

static void write_animation(c_model_animation_graph const *graph, c_model_animation const *animation, s_file_reference *file)
{
	if (animation->contains_compressed_data())
	{
		c_animation_data animation_data;
		s_animation_codec_header const *header;

		animation->get_local_animation_data(&animation_data);
		header = (s_animation_codec_header const *)animation_data.get_compressed_data();
		file_printf(file, " %s\r\n", string_id_get_string_const(animation->name));
		file_printf(file, " CODEC #%i '%s' ERROR= %.04f, RATE= %.04f, SCORE= %.04f\r\n", header->compression_type, g_codec_descriptions[header->compression_type].name, header->error_value, header->compression_rate, compute_codec_score(header->error_value, header->compression_rate));
		write_animation_data(graph, animation, header, file, "  ");
	}

	file_printf(file, "\r\n");
}

static void write_graph_keys(s_file_reference *file, long graph_index)
{
	if (graph_index != NONE)
	{
		c_model_animation_graph const *graph = c_model_animation_graph::get(graph_index);
		long animation_count = graph->get_animation_count();

		file_printf(file, "%s\r\n", tag_get_name(graph_index));
		file_printf(file, " SIZE:%8d  NODES:%8d  ANIMATIONS:%8d\r\n", tag_size(graph_index), graph->get_node_count(), animation_count);

		for (long animation_index = 0; animation_index < animation_count; animation_index++)
		{
			c_model_animation const *animation = graph->get_local_animation(animation_index);

			file_printf(file, "%s\r\n", tag_get_name(graph_index));
			write_animation(graph, animation, file);
		}
	}
}

/* writes what the animations of one graph, or of all graphs that are loaded, consist of */
void animation_compression_write_statistics(bool local_file, long graph_index)
{
	s_file_reference file;
	unsigned long error_code;

	if (local_file)
	{
		file_reference_create_from_path(&file, "animation_compression_stats.txt", false);
	}
	else
	{
		create_report_file_reference(&file, "animation_compression_stats.txt");
	}

	if (file_create(&file) && file_open(&file, FLAG(_permission_write_bit), &error_code))
	{
		s_animation_statistics const *totals = &g_total_statistics;
		tag_iterator iterator;
		long iterator_index;
		long codec;

		g_total_graphs = 0;
		g_total_nodes = 0;
		g_total_animations = 0;
		g_total_graph_size = 0;
		csmemset(&g_total_statistics, 0, sizeof(g_total_statistics));
		csmemset(g_codec_statistics, 0, sizeof(g_codec_statistics));

		file_printf(&file, "\r\n");
		file_printf(&file, "MODEL ANIMATION GRAPH DATA SIZES\r\n");
		file_printf(&file, "For each animation graph, we list out the contents of each animation.\r\n");
		file_printf(&file, "\r\n");
		file_printf(&file, "\r\n");

		if (graph_index == NONE)
		{
			tag_iterator_new(&iterator, 'jmad');

			while ((iterator_index = tag_iterator_next(&iterator)) != NONE)
			{
				write_graph_statistics(&file, iterator_index);
			}
		}
		else
		{
			write_graph_statistics(&file, graph_index);
		}

		file_printf(&file, "\r\n");
		file_printf(&file, "\r\n");
		file_printf(&file, "GRAPH SUMMARY\r\n");
		file_printf(&file, "Final totals and stats for all model animation graphs\r\n");
		file_printf(&file, "% 100s GRAPHS:%8d  SIZE:%8d  NODES:%8d  ANIMATIONS:%8d\r\n", "SUMMARY", g_total_graphs, g_total_graph_size, g_total_nodes, g_total_animations);

		if (g_total_animations)
		{
			g_total_statistics.compression_rate /= g_total_animations;
		}

		write_separator(&file);
		write_column_names(&file, " ");
		write_statistics(&file, "TOTALS", totals);
		write_separator(&file);

		if (g_total_graph_size)
		{
			real movement = totals->movement_size * 100.f / g_total_graph_size;
			real pill_offset = totals->pill_offset_size * 100.f / g_total_graph_size;
			real static_flags = totals->static_flags_size * 100.f / g_total_graph_size;
			real static_data = totals->static_size * 100.f / g_total_graph_size;
			real animated_flags = totals->animated_flags_size * 100.f / g_total_graph_size;
			real animated_data = totals->animated_size * 100.f / g_total_graph_size;
			real graph_overhead = (g_total_graph_size - totals->total_size) * 100.f / g_total_graph_size;

			file_printf(&file, "% 100s", "PERCENTAGES");
			file_printf(&file, " Graph Overhead= %.02f%%  Movement=%.02f%%  Pill=%.02f%%  Static Flags=%.02f%%  Static Data=%.02f%%  Animated Flags=%.02f%%  Animated Data=%.02f%%", graph_overhead, movement, pill_offset, static_flags, static_data, animated_flags, animated_data);
			file_printf(&file, "\r\n");
		}

		file_printf(&file, "\r\n");
		file_printf(&file, "\r\n");
		file_printf(&file, "CODEC USAGE\r\n");
		file_printf(&file, "Summary of data used by each compression codec.\r\n");
		file_printf(&file, "\r\n");
		write_column_names(&file, "CODEC TOTALS");

		for (codec = 0; codec < k_total_animation_codecs; codec++)
		{
			s_codec_statistics *statistics = &g_codec_statistics[codec];
			char name[256];

			csnzprintf(name, sizeof(name) - 1, "CODEC #%i %24s (%6d Animations)", codec, g_codec_descriptions[codec].name, statistics->animation_count);

			if (statistics->animation_count)
			{
				statistics->totals.compression_rate /= statistics->animation_count;
			}

			write_statistics(&file, name, &statistics->totals);
		}

		file_printf(&file, "\r\n");

		for (codec = 0; codec < k_total_animation_codecs; codec++)
		{
			s_component_statistics const *components = g_codec_statistics[codec].totals.animated_components;

			file_printf(&file, "CODEC #%i %24s AVERAGE KEY RATIOS  Rot:%.02f, Trs:%.02f, Scl:%.02f\r\n", codec, g_codec_descriptions[codec].name, components[_orientation_component_rotation].frame_count ? (real)components[_orientation_component_rotation].key_count / components[_orientation_component_rotation].frame_count : 1.f, components[_orientation_component_translation].frame_count ? (real)components[_orientation_component_translation].key_count / components[_orientation_component_translation].frame_count : 1.f, components[_orientation_component_scale].frame_count ? (real)components[_orientation_component_scale].key_count / components[_orientation_component_scale].frame_count : 1.f);
		}

		file_printf(&file, "\r\n");
		file_printf(&file, "CODEC COMPRESSION STATS\r\n");

		for (codec = 0; codec < k_total_animation_codecs; codec++)
		{
			s_codec_statistics *statistics = &g_codec_statistics[codec];

			if (statistics->animation_count)
			{
				real scale = 1.f / statistics->animation_count;

				statistics->error.average *= scale;
				statistics->rate.average *= scale;
				statistics->score.average *= scale;
			}

			file_printf(&file, "CODEC #%2i %s\r\n", codec, g_codec_descriptions[codec].name);
			file_printf(&file, "\tMin Error %.04f\r\n", statistics->error.minimum);
			file_printf(&file, "\tMax Error %.04f\r\n", statistics->error.maximum);
			file_printf(&file, "\tAvg Error %.04f\r\n", statistics->error.average);
			file_printf(&file, "\tMin Rate  %.04f\r\n", statistics->rate.minimum);
			file_printf(&file, "\tMax Rate  %.04f\r\n", statistics->rate.maximum);
			file_printf(&file, "\tAvg Rate  %.04f\r\n", statistics->rate.average);
			file_printf(&file, "\tMin Score %.04f\r\n", statistics->score.minimum);
			file_printf(&file, "\tMax Score %.04f\r\n", statistics->score.maximum);
			file_printf(&file, "\tAvg Score %.04f\r\n", statistics->score.average);
		}

		file_printf(&file, "\r\n");
		file_printf(&file, "\r\n");
		file_printf(&file, "PERFORMANCE\r\n");
		file_printf(&file, "How do we compare to raw data and the equivalent Halo-1 data\r\n");

		{
			s_component_statistics const *static_components = totals->static_components;
			s_component_statistics const *animated_components = totals->animated_components;
			unsigned long raw_rotation = 8 * totals->frame_count * (static_components[_orientation_component_rotation].node_count + animated_components[_orientation_component_rotation].node_count);
			unsigned long raw_translation = 12 * totals->frame_count * (static_components[_orientation_component_translation].node_count + animated_components[_orientation_component_translation].node_count);
			unsigned long raw_scale = 4 * totals->frame_count * (static_components[_orientation_component_scale].node_count + animated_components[_orientation_component_scale].node_count);
			unsigned long raw_size = raw_rotation + raw_translation + raw_scale;
			unsigned long halo1_rotation = 8 * (static_components[_orientation_component_rotation].frame_count + animated_components[_orientation_component_rotation].frame_count);
			unsigned long halo1_translation = 12 * (static_components[_orientation_component_translation].frame_count + animated_components[_orientation_component_translation].frame_count);
			unsigned long halo1_scale = 4 * (static_components[_orientation_component_scale].frame_count + animated_components[_orientation_component_scale].frame_count);
			unsigned long halo1_size = halo1_rotation + halo1_translation + halo1_scale;
			long halo2_size = totals->static_size + totals->animated_size;
			real raw_ratio = raw_size ? (real)halo2_size / raw_size : 0.f;
			real halo1_ratio = halo1_size ? (real)halo2_size / halo1_size : 0.f;

			file_printf(&file, "\r\n");
			file_printf(&file, "THEORETIC RAW ORIENTATION DATA SIZES\r\n");
			file_printf(&file, "rotation %u\r\n", raw_rotation);
			file_printf(&file, "translation %u\r\n", raw_translation);
			file_printf(&file, "scale %u\r\n", raw_scale);
			file_printf(&file, "TOTAL %u\r\n", raw_size);
			file_printf(&file, "\r\n");
			file_printf(&file, "HALO-1 ORIENTATION DATA SIZES\r\n");
			file_printf(&file, "rotation %u\r\n", halo1_rotation);
			file_printf(&file, "translation %u\r\n", halo1_translation);
			file_printf(&file, "scale %u\r\n", halo1_scale);
			file_printf(&file, "TOTAL %u\r\n", halo1_size);
			file_printf(&file, "\r\n");
			file_printf(&file, "HALO-2 ORIENTATION DATA SIZES\r\n");
			file_printf(&file, "TOTAL %d\r\n", halo2_size);
			file_printf(&file, "Halo2/Raw %.02f\r\n", raw_ratio);
			file_printf(&file, "Halo2/Halo1 %.02f\r\n", halo1_ratio);
		}

		file_printf(&file, "\r\n");
		file_printf(&file, "\r\n");
		file_printf(&file, "KEY-FRAME COMPRESSION DUMP\r\n");
		file_printf(&file, "ASCII listing of all keyframes chosen for each animation\r\n");
		file_printf(&file, "\r\n");

		if (graph_index == NONE)
		{
			tag_iterator_new(&iterator, 'jmad');

			while ((iterator_index = tag_iterator_next(&iterator)) != NONE)
			{
				write_graph_keys(&file, iterator_index);
			}
		}
		else
		{
			write_graph_keys(&file, graph_index);
		}

		file_close(&file);
	}
}
