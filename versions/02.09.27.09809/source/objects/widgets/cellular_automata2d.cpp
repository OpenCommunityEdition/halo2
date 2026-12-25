/* ---------- headers */

#include "cseries/system_headers.h"

#include "cseries/cseries.h"
#include "bitmaps/bitmaps.h"
#include "cseries/debug_memory.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "models/render_models.h"
#include "objects/objects.h"
#include "objects/widgets/cellular_automata2d.h"
#include "rasterizer/rasterizer_widgets.h"
#include "rasterizer/xbox/rasterizer_xbox_bitmaps.h"
#include "tag_files/tag_groups.h"

/* ---------- constants */

#define THIS_FILE "\\halo2\\source\\objects\\widgets\\cellular_automata2d.cpp"

#define CELLULAR_AUTOMATA2D_DEFINITION_TAG 'whip'

enum
{
	k_cellular_automata2d_size = 256,
	k_cellular_automata2d_layers = 16,
	k_cells_per_neighborhood = 9,
	k_neighbors_per_cell = 8,
	k_maximum_rules_per_automata2d = 16,
	k_maximum_states_per_rule = 16
};

/* ---------- macros */

#define CELL_STATE(rule_index, state_index) ((byte)(((rule_index) << 4) | (state_index)))
#define CELL_STATE_GET_FIRST_OF_RULE(state) ((state) & 0xF0)

/* ---------- structures */

struct cellular_automata2d_state_definition
{
	char name[32];
	real_rgb_color color;
	short counts_as;
	short pad;
	real initial_placement_weight;
	long unused[6];
	short next_states[k_cells_per_neighborhood];
	short pad2;
};

struct cellular_automata2d_rule_definition
{
	char name[32];
	real_rgb_color tint_color;
	long unused[8];
	tag_block states;
};

struct cellular_automata2d_definition
{
	short updates_per_second;
	short pad;
	real dead_cell_penalty;
	real live_cell_bonus;
	long unused[20];

	short height_map_width;
	short height_map_height;
	real height_map_cell_width;
	real height_map_height_scale;
	real_vector2d height_map_velocity;
	long unused2[7];
	string_id height_map_marker_name;
	unsigned long interpolation_flags;
	real_rgb_color foreground_color;
	real_rgb_color background_color;
	long unused3[19];

	short detail_map_width;
	short detail_map_height;
	real detail_map_cell_width;
	real_vector2d detail_map_velocity;
	long unused4[12];
	string_id detail_map_marker_name;
	short detail_texture_width;
	short pad2;
	long unused5[12];
	tag_reference detail_texture;
	long unused6[40];

	tag_block rules;
};

struct cellular_automata2d_cell
{
	byte value;
	byte state;
};

struct cellular_automata2d
{
	real accumulator;
	real update_period;
	byte dead_cell_penalty;
	byte live_cell_bonus;
	cellular_automata2d_cell *cells;
	cellular_automata2d_cell *row_buffer;
	bitmap_data *bitmap;

	unsigned long interpolation_flags;
	real_rgb_color foreground_color;
	real_rgb_color background_color;
	real height_map_cell_width;
	real height_map_height_scale;
	short height_map_width;
	short height_map_height;
	real_vector2d height_map_velocity;
	string_id height_map_marker_name;
	real_vector2d height_map_offset;

	byte next_states[k_cellular_automata2d_size][k_cells_per_neighborhood];
	word colors[k_cellular_automata2d_size];
	byte counts_as[k_cellular_automata2d_size];
	byte placement_weights[k_cellular_automata2d_size];

	real detail_map_cell_width;
	short detail_map_width;
	short detail_map_height;
	real_vector2d detail_map_velocity;
	long detail_texture_index;
	short detail_texture_width;
	string_id detail_map_marker_name;
	real_vector2d detail_map_offset;
	real_vector2d detail_map_cell_offset;

	bool submitted;
	bool needs_update;
};

/* ---------- prototypes */

static void cellular_automata2d_render_height_map(cellular_automata2d const *automata, real_matrix4x3 const *matrix);
static void cellular_automata2d_render_detail_map(cellular_automata2d const *automata, real_matrix4x3 const *matrix);
static void cellular_automata2d_build_rules(long definition_index, byte (*next_states)[k_cells_per_neighborhood], word *colors, byte *counts_as, byte *placement_weights);
static void cellular_automata2d_update_cells(cellular_automata2d *automata);
static void cellular_automata2d_update_offsets(cellular_automata2d *automata);
static void cellular_automata2d_update_bitmap(cellular_automata2d *automata);
static byte cellular_automata2d_random(void);
static void cellular_automata2d_place_cells(cellular_automata2d *automata, short rule_index);
static void cellular_automata2d_render_height_map_immediate(long object_index, long widget_index);
static void cellular_automata2d_render_detail_map_immediate(long object_index, long widget_index);

/* ---------- globals */

static cellular_automata2d *global_cellular_automata2d;

static unsigned long cellular_automata2d_random_seed = 'uber';

static short const neighbor_x_offsets[k_cells_per_neighborhood] = { 1, 1, -1, -1, 0, 1, 0, -1, 0 };
static short const neighbor_y_offsets[k_cells_per_neighborhood] = { 1, -1, -1, 1, 1, 0, -1, 0, 0 };

/* ---------- public code */

long cellular_automata2d_new(long definition_index)
{
	cellular_automata2d_definition const *definition = (cellular_automata2d_definition const *)tag_get(CELLULAR_AUTOMATA2D_DEFINITION_TAG, definition_index);
	cellular_automata2d *automata = (cellular_automata2d *)match_malloc(THIS_FILE, 227, sizeof(cellular_automata2d));

	global_cellular_automata2d = automata;

	if (automata)
	{
		bool success = true;

		automata->accumulator = 0.0f;
		automata->update_period = definition->updates_per_second > 0 ? 1.0f / (real)definition->updates_per_second : 0.1f;
		automata->needs_update = true;
		automata->submitted = false;
		automata->dead_cell_penalty = (byte)(definition->dead_cell_penalty * 255.0f);
		automata->live_cell_bonus = (byte)(definition->live_cell_bonus * 255.0f);
		automata->height_map_height_scale = definition->height_map_height_scale;
		automata->interpolation_flags = definition->interpolation_flags;
		automata->foreground_color = definition->foreground_color;
		automata->background_color = definition->background_color;
		automata->height_map_cell_width = definition->height_map_cell_width;
		automata->height_map_height_scale = definition->height_map_height_scale;
		automata->height_map_width = definition->height_map_width;
		automata->height_map_height = definition->height_map_height;
		automata->height_map_velocity = definition->height_map_velocity;
		automata->height_map_marker_name = definition->height_map_marker_name;
		automata->height_map_offset.i = automata->height_map_offset.j = 0.0f;
		automata->detail_texture_index = definition->detail_texture.index;
		automata->detail_texture_width = definition->detail_texture_width;
		automata->detail_map_cell_width = definition->detail_map_cell_width;
		automata->detail_map_width = definition->detail_map_width;
		automata->detail_map_height = definition->detail_map_height;
		automata->detail_map_velocity = definition->detail_map_velocity;
		automata->detail_map_marker_name = definition->detail_map_marker_name;
		automata->detail_map_offset.i = automata->detail_map_offset.j = 0.0f;

		cellular_automata2d_build_rules(definition_index, automata->next_states, automata->colors, automata->counts_as, automata->placement_weights);

		automata->cells = (cellular_automata2d_cell *)match_malloc(THIS_FILE, 268, k_cellular_automata2d_size * k_cellular_automata2d_size * sizeof(cellular_automata2d_cell));
		automata->row_buffer = (cellular_automata2d_cell *)match_malloc(THIS_FILE, 269, 2 * k_cellular_automata2d_size * sizeof(cellular_automata2d_cell));

		if (automata->cells && automata->row_buffer)
		{
			cellular_automata2d_place_cells(automata, 0);
		}
		else
		{
			success = false;
		}

		automata->bitmap = bitmap_2d_new(k_cellular_automata2d_size, k_cellular_automata2d_size, 0, _bitmap_format_a4r4g4b4, FLAG(_bitmap_linear_bit));

		if (automata->bitmap && rasterizer_bitmap_new(automata->bitmap) && success)
		{
			return 1;
		}
	}

	return NONE;
}

void cellular_automata2d_delete(void)
{
	cellular_automata2d *automata = global_cellular_automata2d;

	match_assert(THIS_FILE, 305, automata);

	bitmap_delete(automata->bitmap);
	match_free(THIS_FILE, 308, automata->cells);
	match_free(THIS_FILE, 309, automata->row_buffer);
	match_free(THIS_FILE, 310, automata);
	global_cellular_automata2d = NULL;
}

void cellular_automata2d_submit(long object_index, long widget_index)
{
	cellular_automata2d *automata = global_cellular_automata2d;
	object_marker marker;

	match_assert(THIS_FILE, 323, automata);

	automata->submitted = true;

	object_get_markers_by_string_id(object_index, automata->height_map_marker_name, &marker, 1);
	rasterizer_widget_submit(object_index, widget_index, &marker.matrix.position, cellular_automata2d_render_height_map_immediate, "cellular_automata2d heightmap");

	object_get_markers_by_string_id(object_index, automata->detail_map_marker_name, &marker, 1);
	rasterizer_widget_submit(object_index, widget_index, &marker.matrix.position, cellular_automata2d_render_detail_map_immediate, "cellular_automata2d detailmap");
}

void cellular_automata2d_update(real dt)
{
	cellular_automata2d *automata = global_cellular_automata2d;

	if (automata && automata->submitted)
	{
		if (!automata->needs_update)
		{
			automata->accumulator += dt;

			if (automata->accumulator <= automata->update_period)
			{
				automata->submitted = false;
				return;
			}

			automata->accumulator -= automata->update_period;

			if (automata->accumulator > automata->update_period)
			{
				automata->accumulator = automata->update_period;
			}
		}

		cellular_automata2d_update_cells(automata);
		cellular_automata2d_update_bitmap(automata);
		cellular_automata2d_update_offsets(automata);
		automata->needs_update = false;
		automata->submitted = false;
	}
}

/* ---------- private code */

static void cellular_automata2d_render_height_map_immediate(long object_index, long widget_index)
{
	cellular_automata2d const *automata = global_cellular_automata2d;
	object_marker marker;

	match_assert(THIS_FILE, 433, automata);

	object_get_markers_by_string_id(object_index, automata->height_map_marker_name, &marker, 1);
	cellular_automata2d_render_height_map(automata, &marker.matrix);
}

static void cellular_automata2d_render_height_map(cellular_automata2d const *automata, real_matrix4x3 const *matrix)
{
	rasterizer_widget_begin(
		_rasterizer_widget_type_world_space,
		_rasterizer_widget_blend_mode_alpha_test_vertex_alpha,
		FLAG(_rasterizer_widget_two_sided_bit) | FLAG(_rasterizer_widget_zbuffer_bit) | FLAG(_rasterizer_widget_zbuffer_write_bit));

	if (!rasterizer_widget_set_texture_direct(0, automata->bitmap, 0))
	{
		real u0 = automata->height_map_offset.i;
		real v0 = automata->height_map_offset.j;
		real u1 = (real)automata->height_map_width * (1.0f / k_cellular_automata2d_size) + u0;
		real v1 = (real)automata->height_map_height * (1.0f / k_cellular_automata2d_size) + v0;

		for (long layer_index = k_cellular_automata2d_layers - 1; layer_index > 0; layer_index--)
		{
			real layer_fraction = (real)layer_index * (1.0f / (k_cellular_automata2d_layers - 1));
			real width = (real)automata->height_map_width * automata->height_map_cell_width;
			real height = (real)automata->height_map_height * automata->height_map_cell_width;
			real layer_height = layer_fraction * automata->height_map_height_scale;
			real_point3d points[4];
			real_vector2d texcoords[4];
			real_argb_color color;

			texcoords[0].i = u0;
			texcoords[0].j = v0;
			texcoords[1].i = u1;
			texcoords[1].j = v0;
			texcoords[2].i = u1;
			texcoords[2].j = v1;
			texcoords[3].i = u0;
			texcoords[3].j = v1;

			points[0] = matrix->position;
			point_from_line3d(&points[0], &matrix->forward, width, &points[1]);
			point_from_line3d(&points[1], &matrix->left, height, &points[2]);
			point_from_line3d(&points[0], &matrix->left, height, &points[3]);

			for (long point_index = 0; point_index < NUMBEROF(points); point_index++)
			{
				point_from_line3d(&points[point_index], &matrix->up, layer_height, &points[point_index]);
			}

			rgb_colors_interpolate(&color.rgb, automata->interpolation_flags, &automata->foreground_color, &automata->background_color, layer_fraction);
			color.alpha = 1.0f;
			rasterizer_widget_set_color(&color);
			rasterizer_widget_set_alpha_test(6, (real)(layer_index | (layer_index << 4)) * (1.0f / 255.0f));
			rasterizer_widget_draw_quad(points, texcoords, NULL, NULL);
		}
	}

	rasterizer_widget_end();
}

static void cellular_automata2d_render_detail_map_immediate(long object_index, long widget_index)
{
	cellular_automata2d const *automata = global_cellular_automata2d;
	object_marker marker;

	match_assert(THIS_FILE, 517, automata);

	object_get_markers_by_string_id(object_index, automata->detail_map_marker_name, &marker, 1);
	cellular_automata2d_render_detail_map(automata, &marker.matrix);
}

static void cellular_automata2d_render_detail_map(cellular_automata2d const *automata, real_matrix4x3 const *matrix)
{
	rasterizer_widget_begin(
		_rasterizer_widget_type_world_space,
		_rasterizer_widget_blend_mode_additive_two_textures,
		FLAG(_rasterizer_widget_two_sided_bit) | FLAG(_rasterizer_widget_zbuffer_bit));

	if (!rasterizer_widget_set_texture_direct(0, automata->bitmap, FLAG(_rasterizer_widget_texture_point_sample_bit)) &&
		!rasterizer_widget_set_texture(1, automata->detail_texture_index, 0, 0))
	{
		real cell_width = automata->detail_map_cell_width;
		real half_cell_width = cell_width * 0.5f;
		real detail_u = (real)automata->detail_map_width / (real)automata->detail_texture_width;
		real detail_v = (real)automata->detail_map_height / (real)automata->detail_texture_width;
		real detail_cell = 1.0f / (real)automata->detail_texture_width;
		real u0 = automata->detail_map_cell_offset.i;
		real u1 = (real)automata->detail_map_width * (1.0f / k_cellular_automata2d_size) + u0;
		real v0 = automata->detail_map_cell_offset.j;
		real v1 = (real)automata->detail_map_height * (1.0f / k_cellular_automata2d_size) + v0;

		for (long dimension = 0; dimension < 3; dimension++)
		{
			short slice_count;

			switch (dimension)
			{
			case 0:
				slice_count = automata->detail_map_width;
				break;
			case 1:
				slice_count = automata->detail_map_height;
				break;
			case 2:
				slice_count = 1;
				break;
			default:
				match_vassert(THIS_FILE, 573, false, "unreachable");
			}

			for (short slice_index = 0; slice_index < slice_count; slice_index++)
			{
				real slice0 = (real)slice_index * (1.0f / k_cellular_automata2d_size);
				real slice1 = slice0 + (1.0f / k_cellular_automata2d_size);
				real slice_offset = (real)slice_index * cell_width + half_cell_width;
				real width = (real)automata->detail_map_width * automata->detail_map_cell_width;
				real height = (real)automata->detail_map_height * automata->detail_map_cell_width;
				real_vector2d texcoords[4];
				real_vector2d detail_texcoords[4];
				real_point3d points[4];
				real detail_u1;
				real detail_v1;

				switch (dimension)
				{
				case 0:
					texcoords[0].i = slice0 + u0;
					texcoords[0].j = v0;
					texcoords[1].i = slice0 + u0;
					texcoords[1].j = v1;
					texcoords[2].i = slice1 + u0;
					texcoords[2].j = v1;
					texcoords[3].i = slice1 + u0;
					texcoords[3].j = v0;
					break;
				case 1:
					texcoords[0].i = u0;
					texcoords[0].j = slice0 + v0;
					texcoords[1].i = u1;
					texcoords[1].j = slice0 + v0;
					texcoords[2].i = u1;
					texcoords[2].j = slice1 + v0;
					texcoords[3].i = u0;
					texcoords[3].j = slice1 + v0;
					break;
				case 2:
					texcoords[0].i = u0;
					texcoords[0].j = v0;
					texcoords[1].i = u1;
					texcoords[1].j = v0;
					texcoords[2].i = u1;
					texcoords[2].j = v1;
					texcoords[3].i = u0;
					texcoords[3].j = v1;
					break;
				}

				switch (dimension)
				{
				case 0:
					detail_u1 = detail_v;
					detail_v1 = detail_cell;
					break;
				case 1:
					detail_u1 = detail_u;
					detail_v1 = detail_cell;
					break;
				case 2:
					detail_u1 = detail_u;
					detail_v1 = detail_v;
					break;
				}

				detail_texcoords[0].i = 0.0f;
				detail_texcoords[0].j = 0.0f;
				detail_texcoords[1].i = detail_u1;
				detail_texcoords[1].j = 0.0f;
				detail_texcoords[2].i = detail_u1;
				detail_texcoords[2].j = detail_v1;
				detail_texcoords[3].i = 0.0f;
				detail_texcoords[3].j = detail_v1;

				real_vector3d const *normal;

				points[0] = matrix->position;

				switch (dimension)
				{
				case 0:
					point_from_line3d(&points[0], &matrix->left, height, &points[1]);
					point_from_line3d(&points[1], &matrix->up, cell_width, &points[2]);
					point_from_line3d(&points[0], &matrix->up, cell_width, &points[3]);
					normal = &matrix->forward;
					break;
				case 1:
					point_from_line3d(&points[0], &matrix->forward, width, &points[1]);
					point_from_line3d(&points[1], &matrix->up, cell_width, &points[2]);
					point_from_line3d(&points[0], &matrix->up, cell_width, &points[3]);
					normal = &matrix->left;
					break;
				case 2:
					point_from_line3d(&points[0], &matrix->forward, width, &points[1]);
					point_from_line3d(&points[1], &matrix->left, height, &points[2]);
					point_from_line3d(&points[0], &matrix->left, height, &points[3]);
					normal = &matrix->up;
					break;
				}

				for (long point_index = 0; point_index < NUMBEROF(points); point_index++)
				{
					point_from_line3d(&points[point_index], normal, dimension == 2 ? half_cell_width : slice_offset, &points[point_index]);
				}

				rasterizer_widget_draw_quad(points, texcoords, detail_texcoords, NULL);
			}
		}
	}

	rasterizer_widget_end();
}

static void cellular_automata2d_build_rules(long definition_index, byte (*next_states)[k_cells_per_neighborhood], word *colors, byte *counts_as, byte *placement_weights)
{
	cellular_automata2d_definition const *definition = (cellular_automata2d_definition const *)tag_get(CELLULAR_AUTOMATA2D_DEFINITION_TAG, definition_index);

	csmemset(next_states, 0, k_cellular_automata2d_size * k_cells_per_neighborhood);
	csmemset(colors, NONE, k_cellular_automata2d_size * sizeof(word));
	csmemset(counts_as, 0, k_cellular_automata2d_size);
	csmemset(placement_weights, NONE, k_cellular_automata2d_size);

	for (short rule_index = 0; rule_index < definition->rules.count; rule_index++)
	{
		cellular_automata2d_rule_definition const *rule = TAG_BLOCK_GET_ELEMENT(&definition->rules, rule_index, cellular_automata2d_rule_definition);
		real total_weight = 0.0f;
		byte weight = 0;
		short state_index;

		for (state_index = 0; state_index < rule->states.count; state_index++)
		{
			cellular_automata2d_state_definition const *state = TAG_BLOCK_GET_ELEMENT(&rule->states, state_index, cellular_automata2d_state_definition);
			long cell_state = (rule_index << 4) | state_index;

			counts_as[cell_state] = state_index ? (byte)MIN((byte)state->counts_as, k_neighbors_per_cell) : 0;

			long red = (long)(state->color.red * rule->tint_color.red * 15.0f);
			long green = (long)(state->color.green * rule->tint_color.green * 15.0f);
			long blue = (long)(state->color.blue * rule->tint_color.blue * 15.0f);

			colors[cell_state] = (word)(blue | ((green | (red << 4)) << 4));

			for (long neighbor_count = 0; neighbor_count < k_cells_per_neighborhood; neighbor_count++)
			{
				short next_state = state->next_states[neighbor_count];

				next_states[cell_state][neighbor_count] = next_state == NONE || next_state == 0 ? 0 : CELL_STATE(rule_index, next_state);
			}
		}

		for (state_index = 0; state_index < rule->states.count; state_index++)
		{
			total_weight += TAG_BLOCK_GET_ELEMENT(&rule->states, state_index, cellular_automata2d_state_definition)->initial_placement_weight;
		}

		if (total_weight > 0.0f)
		{
			for (state_index = 0; state_index < rule->states.count; state_index++)
			{
				cellular_automata2d_state_definition const *state = TAG_BLOCK_GET_ELEMENT(&rule->states, state_index, cellular_automata2d_state_definition);

				weight = (byte)(state->initial_placement_weight * 255.0f * (1.0f / total_weight) + (real)weight);

				if (state_index == rule->states.count - 1)
				{
					weight = UNSIGNED_CHAR_MAX;
				}

				placement_weights[(rule_index << 4) | state_index] = weight;
			}
		}
	}
}

static void cellular_automata2d_update_cells(cellular_automata2d *automata)
{
	byte dead_cell_penalty = automata->dead_cell_penalty;
	byte live_cell_bonus = automata->live_cell_bonus;
	cellular_automata2d_cell *cells = automata->cells;
	cellular_automata2d_cell const *cell = cells;
	short y;

	for (y = 0; y < k_cellular_automata2d_size; y++)
	{
		cellular_automata2d_cell *new_cell = &automata->row_buffer[(y & 1) * k_cellular_automata2d_size];

		for (short x = 0; x < k_cellular_automata2d_size; x++)
		{
			short neighbor_count = 0;
			byte lowest_neighbor_gene = UNSIGNED_CHAR_MAX;

			for (long neighbor_index = 0; neighbor_index < k_neighbors_per_cell; neighbor_index++)
			{
				byte neighbor_x = (byte)(x + neighbor_x_offsets[neighbor_index]);
				byte neighbor_y = (byte)(y + neighbor_y_offsets[neighbor_index]);
				byte neighbor_state = cells[neighbor_y * k_cellular_automata2d_size + neighbor_x].state;

				if (neighbor_state)
				{
					lowest_neighbor_gene = MIN(lowest_neighbor_gene, neighbor_state);
					neighbor_count += automata->counts_as[neighbor_state];
				}
			}

			neighbor_count = MIN(neighbor_count, k_neighbors_per_cell);

			if (cell->state == 0 && neighbor_count > 0)
			{
				match_assert(THIS_FILE, 808, lowest_neighbor_gene!=SHORT_MAX);

				new_cell->state = automata->next_states[CELL_STATE_GET_FIRST_OF_RULE(lowest_neighbor_gene)][neighbor_count];
			}
			else
			{
				new_cell->state = automata->next_states[cell->state][neighbor_count];
			}

			if (new_cell->state)
			{
				new_cell->value = cell->value < (byte)~live_cell_bonus ? cell->value + live_cell_bonus : ~live_cell_bonus;
			}
			else
			{
				new_cell->value = cell->value >= dead_cell_penalty ? cell->value - dead_cell_penalty : 0;
			}

			new_cell++;
			cell++;
		}

		/* A row is written back when the row below no longer needs it. */
		if (y > 0)
		{
			csmemcpy(&cells[(y - 1) * k_cellular_automata2d_size], &automata->row_buffer[((y - 1) & 1) * k_cellular_automata2d_size], k_cellular_automata2d_size * sizeof(cellular_automata2d_cell));
		}
	}

	csmemcpy(&cells[(y - 1) * k_cellular_automata2d_size], &automata->row_buffer[((y - 1) & 1) * k_cellular_automata2d_size], k_cellular_automata2d_size * sizeof(cellular_automata2d_cell));
}

static void cellular_automata2d_update_offsets(cellular_automata2d *automata)
{
	automata->height_map_offset.i = (real)fmod(automata->height_map_velocity.i * (1.0f / k_cellular_automata2d_size) + automata->height_map_offset.i + 1.0f, 1.0f);
	automata->height_map_offset.j = (real)fmod(automata->height_map_velocity.j * (1.0f / k_cellular_automata2d_size) + automata->height_map_offset.j + 1.0f, 1.0f);
	automata->detail_map_offset.i = (real)fmod(automata->detail_map_velocity.i * (1.0f / k_cellular_automata2d_size) + automata->detail_map_offset.i + 1.0f, 1.0f);
	automata->detail_map_offset.j = (real)fmod(automata->detail_map_velocity.j * (1.0f / k_cellular_automata2d_size) + automata->detail_map_offset.j + 1.0f, 1.0f);
	automata->detail_map_cell_offset.i = (real)floor(automata->detail_map_offset.i * (real)k_cellular_automata2d_size) * (1.0f / k_cellular_automata2d_size);
	automata->detail_map_cell_offset.j = (real)floor(automata->detail_map_offset.j * (real)k_cellular_automata2d_size) * (1.0f / k_cellular_automata2d_size);
}

static void cellular_automata2d_update_bitmap(cellular_automata2d *automata)
{
	cellular_automata2d_cell const *cell = automata->cells;
	word *pixel = (word *)automata->bitmap->base_address;

	for (short y = 0; y < k_cellular_automata2d_size; y++)
	{
		for (short x = 0; x < k_cellular_automata2d_size; x++)
		{
			*pixel++ = automata->colors[cell->state] | ((cell->value << 8) & 0xF000);
			cell++;
		}
	}

	rasterizer_bitmap_changed(automata->bitmap);
}

static byte cellular_automata2d_random(void)
{
	cellular_automata2d_random_seed = cellular_automata2d_random_seed * 1664525 + 1013904223;

	return (byte)(cellular_automata2d_random_seed >> 24);
}

static void cellular_automata2d_place_cells(cellular_automata2d *automata, short rule_index)
{
	cellular_automata2d_cell *cell = automata->cells;

	for (short y = 0; y < k_cellular_automata2d_size; y++)
	{
		for (short x = 0; x < k_cellular_automata2d_size; x++)
		{
			byte random_value = cellular_automata2d_random();

			cell->value = 0;

			for (short state_index = 0; state_index < k_maximum_states_per_rule; state_index++)
			{
				if (random_value <= automata->placement_weights[(rule_index << 4) | state_index])
				{
					cell->state = state_index ? CELL_STATE(rule_index, state_index) : 0;
					break;
				}
			}

			cell++;
		}
	}
}
