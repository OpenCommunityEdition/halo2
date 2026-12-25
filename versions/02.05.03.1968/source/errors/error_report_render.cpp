/* ---------- headers */

#include "cseries/cseries.h"
#include "camera/observer.h"
#include "cseries/cseries_errors.h"
#include "errors/error_report_render.h"
#include "main/console.h"
#include "math/color_math.h"
#include "math/real_math.h"
#include "models/model_skinning.h"
#include "render/old_render_debug.h"
#include "render/render.h"
#include "render/render_debug.h"
#include "tag_files/tag_groups.h"

#include <string.h>

/* ---------- constants */

#define THIS_FILE "\\prophets\\source\\errors\\error_report_render.cpp"

enum
{
	k_tag_long_string_length = 255,
	k_maximum_error_report_substrings = 32,
	k_maximum_listed_error_report_categories = 30,
	k_error_report_nodes_per_point = 4
};

enum e_error_report_flags
{
	_error_report_rendered_bit = 0,
	_error_report_tangent_space_bit,
	k_error_report_flags_count
};

/* error_geometry_tangent_space */
enum
{
	_error_geometry_tangent_space_hidden = 0,
	_error_geometry_tangent_space_visible,
	_error_geometry_tangent_space_show_through,
	_error_geometry_tangent_space_strings
};

/* ---------- types */

struct s_error_report_point
{
	real_point3d position;
	byte node_indices[k_error_report_nodes_per_point];
	real node_weights[k_error_report_nodes_per_point];
};

struct s_error_report_line
{
	s_error_report_point points[2];
	real_argb_color color;
};

struct s_error_report_triangle
{
	s_error_report_point points[3];
	real_argb_color color;
};

struct s_error_report_comment
{
	tag_data text;
	s_error_report_point point;
	real_argb_color color;
};

struct s_error_report
{
	short type;
	word flags;
	tag_data text;
	char source_filename[32];
	long source_line_number;
	tag_block vertices;
	tag_block vectors;
	tag_block lines;                                 /* s_error_report_line */
	tag_block triangles;                             /* s_error_report_triangle */
	tag_block quads;
	tag_block comments;                              /* s_error_report_comment */
	long unused1[95];
	long report_key;
	long node_index;
	real_rectangle3d bounds;
	real_argb_color color;
	long unused2[21];
};

struct s_error_report_category
{
	char name[k_tag_long_string_length + 1];
	short report_type;
	word flags;
	long unused[102];
	tag_block reports;                               /* s_error_report */
};

struct s_error_report_render_globals
{
	bool hide_all;
	bool show_all;
	char hidden_substrings[k_maximum_error_report_substrings][k_tag_long_string_length + 1];
	char shown_substrings[k_maximum_error_report_substrings][k_tag_long_string_length + 1];
};

struct s_error_report_list_globals
{
	long frame_index;
	long unrenderable_count;
	long geometry_count;
	long tangent_space_count;
	bool too_many_categories;
	long category_count;
	char const *category_names[k_maximum_listed_error_report_categories];
	long category_unrenderable_counts[k_maximum_listed_error_report_categories];
	long category_geometry_counts[k_maximum_listed_error_report_categories];
	long category_tangent_space_counts[k_maximum_listed_error_report_categories];
};

/* ---------- prototypes */

static bool error_report_is_visible(s_error_report_category const *report_category, s_error_report const *report);
static void error_report_get_render_options(s_error_report_category const *report_category, s_error_report const *report, bool *out_show_through_geometry, bool *out_strings_visible, bool *out_comments_visible);
static bool error_report_is_hidden(s_error_report_category const *report_category, s_error_report const *report);
static bool error_report_is_shown(s_error_report_category const *report_category, s_error_report const *report);
static real_point3d error_report_point_get_position(s_error_report_point const *point, s_model_skinning const *skinning, real_matrix4x3 *out_matrix);

/* ---------- globals */

static s_error_report_render_globals error_report_render_globals = { false, true };
static s_error_report_list_globals error_report_list_globals = { 0 };

bool error_geometry_draw_names = true;
long error_geometry_tangent_space;

/* ---------- code */

void error_report_show_substring(char const *substring)
{
	bool found = false;
	long i;

	match_assert(THIS_FILE, 81, substring);
	match_assert(THIS_FILE, 82, strlen(substring) <= k_tag_long_string_length);

	for (i = 0; i < k_maximum_error_report_substrings; i++)
	{
		if (csstristr(error_report_render_globals.hidden_substrings[i], substring))
		{
			csstrnzcpy(error_report_render_globals.hidden_substrings[i], "", sizeof(error_report_render_globals.hidden_substrings[i]));
		}
	}

	for (i = 0; i < k_maximum_error_report_substrings; i++)
	{
		if (csstristr(error_report_render_globals.shown_substrings[i], substring))
		{
			csstrnzcpy(error_report_render_globals.shown_substrings[i], substring, sizeof(error_report_render_globals.shown_substrings[i]));
			found = true;
			break;
		}
	}

	if (!found)
	{
		for (i = 0; i < k_maximum_error_report_substrings; i++)
		{
			if (!error_report_render_globals.shown_substrings[i][0])
			{
				csstrnzcpy(error_report_render_globals.shown_substrings[i], substring, sizeof(error_report_render_globals.shown_substrings[i]));
				found = true;
				break;
			}
		}
	}

	if (!found)
	{
		error(_error_silent, "tried to filter error rendering by too many substrings - max is %d", k_maximum_error_report_substrings);
	}
}

void error_report_hide_substring(char const *substring)
{
	bool found = false;
	long i;

	match_assert(THIS_FILE, 132, substring);
	match_assert(THIS_FILE, 133, strlen(substring) <= k_tag_long_string_length);

	for (i = 0; i < k_maximum_error_report_substrings; i++)
	{
		if (csstristr(error_report_render_globals.shown_substrings[i], substring))
		{
			csstrnzcpy(error_report_render_globals.shown_substrings[i], "", sizeof(error_report_render_globals.shown_substrings[i]));
		}
	}

	for (i = 0; i < k_maximum_error_report_substrings; i++)
	{
		if (csstristr(error_report_render_globals.hidden_substrings[i], substring))
		{
			csstrnzcpy(error_report_render_globals.hidden_substrings[i], substring, sizeof(error_report_render_globals.hidden_substrings[i]));
			found = true;
			break;
		}
	}

	if (!found)
	{
		for (i = 0; i < k_maximum_error_report_substrings; i++)
		{
			if (!error_report_render_globals.hidden_substrings[i][0])
			{
				csstrnzcpy(error_report_render_globals.hidden_substrings[i], substring, sizeof(error_report_render_globals.hidden_substrings[i]));
				found = true;
				break;
			}
		}
	}

	if (!found)
	{
		error(_error_silent, "tried to filter error rendering by too many substrings - max is %d", k_maximum_error_report_substrings);
	}
}

void error_report_show_all(void)
{
	error_report_render_globals.show_all = true;
	error_report_render_globals.hide_all = false;

	for (long i = 0; i < k_maximum_error_report_substrings; i++)
	{
		csstrnzcpy(error_report_render_globals.hidden_substrings[i], "", sizeof(error_report_render_globals.hidden_substrings[i]));
	}
}

void error_report_hide_all(void)
{
	error_report_render_globals.hide_all = true;
	error_report_render_globals.show_all = false;

	for (long i = 0; i < k_maximum_error_report_substrings; i++)
	{
		csstrnzcpy(error_report_render_globals.shown_substrings[i], "", sizeof(error_report_render_globals.shown_substrings[i]));
	}
}

void error_report_list(void)
{
	if (error_report_list_globals.category_count == 0)
	{
		console_printf("no error reports to list");
	}
	else if (error_report_list_globals.geometry_count == 0 && error_report_list_globals.unrenderable_count == 0 && error_report_list_globals.tangent_space_count == 0)
	{
		console_printf("no errors found");
	}
	else
	{
		bool clear_console = true;
		long i;

		if (error_report_list_globals.geometry_count > 0)
		{
			if (clear_console)
			{
				console_clear();
				clear_console = false;
			}

			console_printf("%d error geometry reports%s:", error_report_list_globals.geometry_count, error_report_list_globals.too_many_categories ? " (TOO MANY TYPES TO LIST)" : "");

			for (i = 0; i < error_report_list_globals.category_count; i++)
			{
				char const *name = error_report_list_globals.category_names[i];
				long count = error_report_list_globals.category_geometry_counts[i];

				if (count > 0)
				{
					console_printf("%4d %s", count, name);
				}
			}
		}

		if (error_report_list_globals.unrenderable_count > 0)
		{
			if (clear_console)
			{
				console_clear();
				clear_console = false;
			}

			console_printf("%d unrenderable errors%s:", error_report_list_globals.unrenderable_count, error_report_list_globals.too_many_categories ? " (TOO MANY TYPES TO LIST)" : "");

			for (i = 0; i < error_report_list_globals.category_count; i++)
			{
				char const *name = error_report_list_globals.category_names[i];
				long count = error_report_list_globals.category_unrenderable_counts[i];

				if (count > 0)
				{
					console_printf("%4d %s", count, name);
				}
			}
		}

		if (error_report_list_globals.tangent_space_count > 0)
		{
			if (clear_console)
			{
				console_clear();
				clear_console = false;
			}

			console_printf("%d tangentspace errors%s:", error_report_list_globals.tangent_space_count, error_report_list_globals.too_many_categories ? " (TOO MANY TYPES TO LIST)" : "");

			for (i = 0; i < error_report_list_globals.category_count; i++)
			{
				char const *name = error_report_list_globals.category_names[i];
				long count = error_report_list_globals.category_tangent_space_counts[i];

				if (count > 0)
				{
					console_printf("%4d %s", count, name);
				}
			}
		}
	}
}

void error_report_render(tag_block const *report_categories, s_model_skinning const *skinning)
{
	long category_index;

	if (error_report_list_globals.frame_index != render_globals.frame_index)
	{
		error_report_list_globals.frame_index = render_globals.frame_index;
		error_report_list_globals.category_count = 0;
		error_report_list_globals.geometry_count = 0;
		error_report_list_globals.unrenderable_count = 0;
		error_report_list_globals.tangent_space_count = 0;
		error_report_list_globals.too_many_categories = false;
	}

	match_assert(THIS_FILE, 316, report_categories);

	for (category_index = 0; category_index < report_categories->count; category_index++)
	{
		s_error_report_category const *report_category = TAG_BLOCK_GET_ELEMENT(report_categories, category_index, s_error_report_category);
		long report_index;
		long list_index = NONE;
		long search_index;

		for (search_index = 0; search_index < error_report_list_globals.category_count; search_index++)
		{
			if (strncmp(error_report_list_globals.category_names[search_index], report_category->name, strlen(error_report_list_globals.category_names[search_index])) == 0)
			{
				list_index = search_index;
				break;
			}
		}

		if (list_index == NONE)
		{
			if (error_report_list_globals.category_count < k_maximum_listed_error_report_categories)
			{
				list_index = error_report_list_globals.category_count++;
				error_report_list_globals.category_names[list_index] = report_category->name;
				error_report_list_globals.category_geometry_counts[list_index] = 0;
				error_report_list_globals.category_unrenderable_counts[list_index] = 0;
				error_report_list_globals.category_tangent_space_counts[list_index] = 0;
			}
			else
			{
				error_report_list_globals.too_many_categories = true;
			}
		}

		for (report_index = 0; report_index < report_category->reports.count; report_index++)
		{
			s_error_report const *report = TAG_BLOCK_GET_ELEMENT(&report_category->reports, report_index, s_error_report);

			if (TEST_FLAG(report->flags, _error_report_tangent_space_bit))
			{
				error_report_list_globals.tangent_space_count++;

				if (list_index != NONE)
				{
					error_report_list_globals.category_tangent_space_counts[list_index]++;
				}
			}
			else if (TEST_FLAG(report->flags, _error_report_rendered_bit))
			{
				error_report_list_globals.geometry_count++;

				if (list_index != NONE)
				{
					error_report_list_globals.category_geometry_counts[list_index]++;
				}
			}
			else
			{
				error_report_list_globals.unrenderable_count++;

				if (list_index != NONE)
				{
					error_report_list_globals.category_unrenderable_counts[list_index]++;
				}
			}

			if (TEST_FLAG(report->flags, _error_report_rendered_bit) && error_report_is_visible(report_category, report))
			{
				bool show_through_geometry;
				bool strings_visible;
				bool comments_visible;
				real_matrix4x3 matrix;
				long index;

				error_report_get_render_options(report_category, report, &show_through_geometry, &strings_visible, &comments_visible);

				for (index = 0; index < report->lines.count; index++)
				{
					s_error_report_line const *line = TAG_BLOCK_GET_ELEMENT(&report->lines, index, s_error_report_line);
					real_point3d p0 = error_report_point_get_position(&line->points[0], skinning, NULL);
					real_point3d p1 = error_report_point_get_position(&line->points[1], skinning, NULL);

					render_debug_line(&p0, &p1, &line->color);
				}

				for (index = 0; index < report->triangles.count; index++)
				{
					s_error_report_triangle const *triangle = TAG_BLOCK_GET_ELEMENT(&report->triangles, index, s_error_report_triangle);
					real_point3d p_a = error_report_point_get_position(&triangle->points[0], skinning, NULL);
					real_point3d p_b = error_report_point_get_position(&triangle->points[1], skinning, NULL);
					real_point3d p_c = error_report_point_get_position(&triangle->points[2], skinning, NULL);

					render_debug_triangle(&p_a, &p_b, &p_c, &triangle->color);
				}

				if (strings_visible && error_geometry_draw_names)
				{
					bool printed = false;
					real_point3d position;

					position.x = (report->bounds.x0 + report->bounds.x1) / 2.0f;
					position.y = (report->bounds.y0 + report->bounds.y1) / 2.0f;
					position.z = (report->bounds.z0 + report->bounds.z1) / 2.0f;

					if (skinning && report->node_index >= 0 && report->node_index < skinning->base_node_matrix_count)
					{
						model_skinning_transform_point(skinning, report->node_index, &position, &position);
					}

					if (comments_visible)
					{
						for (index = 0; index < report->comments.count; index++)
						{
							s_error_report_comment const *comment = TAG_BLOCK_GET_ELEMENT(&report->comments, index, s_error_report_comment);
							real_point3d point = error_report_point_get_position(&comment->point, skinning, &matrix);

							OLD_render_debug_string_at_point(&point, (char const *)tag_data_get_pointer(&comment->text, 0, comment->text.size), &comment->color);
							printed = true;
						}
					}

					if (!printed)
					{
						OLD_render_debug_string_at_point(&position, report_category->name, &report->color);
					}
				}
			}
		}
	}
}

/* ---------- private code */

static bool error_report_is_visible(s_error_report_category const *report_category, s_error_report const *report)
{
	if (TEST_FLAG(report->flags, _error_report_tangent_space_bit))
	{
		return error_geometry_tangent_space > _error_geometry_tangent_space_hidden;
	}

	if (error_report_is_shown(report_category, report))
	{
		return true;
	}

	if (error_report_render_globals.hide_all)
	{
		match_assert(THIS_FILE, 477, !error_report_render_globals.show_all);

		return false;
	}

	if (error_report_is_hidden(report_category, report))
	{
		return false;
	}

	return true;
}

static void error_report_get_render_options(s_error_report_category const *report_category, s_error_report const *report, bool *out_show_through_geometry, bool *out_strings_visible, bool *out_comments_visible)
{
	observer_result const *camera = observer_get_camera(0);
	bool show_through_geometry = false;
	bool strings_visible = false;
	bool camera_nearby = false;

	match_assert(THIS_FILE, 502, report_category && report);

	if (camera &&
		report->bounds.x0 - 4.0f < camera->position.x && report->bounds.x1 + 4.0f > camera->position.x &&
		report->bounds.y0 - 4.0f < camera->position.y && report->bounds.y1 + 4.0f > camera->position.y &&
		report->bounds.z0 - 4.0f < camera->position.z && report->bounds.z1 + 4.0f > camera->position.z)
	{
		camera_nearby = true;
	}

	if (TEST_FLAG(report->flags, _error_report_tangent_space_bit) && error_geometry_tangent_space >= _error_geometry_tangent_space_show_through)
	{
		show_through_geometry = true;
	}

	if (TEST_FLAG(report->flags, _error_report_tangent_space_bit) && error_geometry_tangent_space < _error_geometry_tangent_space_strings)
	{
		/* only the vectors: the names would cover them */
	}
	else if (error_report_is_shown(report_category, report) || error_report_render_globals.show_all)
	{
		strings_visible = true;
	}

	match_assert(THIS_FILE, 531, (out_show_through_geometry != NULL) && (out_strings_visible != NULL) && (out_comments_visible != NULL));

	*out_show_through_geometry = show_through_geometry;
	*out_strings_visible = strings_visible;
	*out_comments_visible = camera_nearby && strings_visible;
}

static bool error_report_is_hidden(s_error_report_category const *report_category, s_error_report const *report)
{
	bool hidden = false;

	if (TEST_FLAG(report->flags, _error_report_tangent_space_bit))
	{
		hidden = error_geometry_tangent_space <= _error_geometry_tangent_space_hidden;
	}
	else
	{
		for (long i = 0; i < k_maximum_error_report_substrings; i++)
		{
			if (error_report_render_globals.hidden_substrings[i][0] && csstristr(report_category->name, error_report_render_globals.hidden_substrings[i]))
			{
				hidden = true;
				break;
			}
		}
	}

	return hidden;
}

static bool error_report_is_shown(s_error_report_category const *report_category, s_error_report const *report)
{
	bool shown = false;

	if (TEST_FLAG(report->flags, _error_report_tangent_space_bit))
	{
		shown = error_geometry_tangent_space >= _error_geometry_tangent_space_show_through;
	}
	else
	{
		for (long i = 0; i < k_maximum_error_report_substrings; i++)
		{
			if (error_report_render_globals.shown_substrings[i][0] && csstristr(report_category->name, error_report_render_globals.shown_substrings[i]))
			{
				shown = true;
				break;
			}
		}
	}

	return shown;
}

static real_point3d error_report_point_get_position(s_error_report_point const *point, s_model_skinning const *skinning, real_matrix4x3 *out_matrix)
{
	real_point3d position;

	match_assert(THIS_FILE, 610, point);

	if (skinning)
	{
		real_matrix4x3 matrix;

		model_skinning_build_blended_matrix(skinning, point->node_indices, point->node_weights, NUMBEROF(point->node_indices), &matrix);
		matrix4x3_transform_point(&matrix, &point->position, &position);

		if (out_matrix)
		{
			*out_matrix = matrix;
		}
	}
	else
	{
		position = point->position;
	}

	return position;
}
