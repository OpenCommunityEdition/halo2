/* ---------- headers */

#include "cseries/cseries.h"
#include "bitmaps/bitmap_group.h"
#include "bitmaps/bitmap_utilities.h"
#include "bitmaps/bitmaps.h"
#include "cseries/cseries_windows.h"
#include "cseries/progress.h"
#include "cseries/track_memory.h"
#include "errors/error_report.h"
#include "game/game.h"
#include "game/game_options.h"
#include "geometry/geometry_definitions_new.h"
#include "main/main_game.h"
#include "math/color_math.h"
#include "math/random_math.h"
#include "math/real_math.h"
#include "math/spherical_harmonics.h"
#include "memory/array.h"
#include "memory/data.h"
#include "objects/lights.h"
#include "objects/objects.h"
#include "saved_games/game_state.h"
#include "scenario/scenario.h"
#include "scenario/scenario_definitions.h"
#include "structures/structure_bsp_definitions.h"
#include "structures/structure_lightmap_definitions.h"
#include "tag_files/tag_files.h"
#include "tag_files/tag_group_tags.h"
#include "tag_files/tag_groups.h"
#include "tool/lightmaps/light_transport_manager.h"
#include "tool/lightmaps/lightmap_datum.h"
#include "tool/lightmaps/lightmap_light.h"
#include "tool/lightmaps/lightmap_proxy.h"
#include "tool/lightmaps/lightmap_render_model.h"
#include "tool/lightmaps/lightmaps.h"
#include "tool/lightmaps/lightmaps_util.h"
#include "tool/lightmaps/nu_grid.h"
#include "tool/lightmaps/photon_map.h"
#include "tool/tool.h"

#include <map>
#include <stdio.h>
#include <stdlib.h>

/* ---------- constants */

#define THIS_FILE ".\\lightmaps\\lightmaps.cpp"

#define k_lightmap_random_seed 0xCAFEBEEF
#define k_light_probe_surface_offset 0.001f
#define k_light_probe_sample_point_tolerance 0.001f

/* the average radiance that the cube map of a light probe is scaled to */
#define k_light_probe_average_radiance 0.3f

enum
{
	k_maximum_lightmap_bitmap_size = 1024,
	k_light_probe_cube_map_dimension = 128,
	k_light_probe_harmonics_order = 3,
	k_light_probe_coefficient_count = k_light_probe_harmonics_order * k_light_probe_harmonics_order,
	k_light_probe_theta_sample_count = 3,
	k_light_probe_phi_sample_count = 6
};

enum
{
	_light_probe_keep_coefficients_bit = 1
};

/* ---------- types */

struct s_lightmap_quality_setting
{
	char const *name;
	byte pixel_sample_count;
	long monte_carlo_theta_sample_count;
	bool store_direct_photons;
	long photon_count;
	bool hidden;
	real radiance_estimate_scale;
	bool checkerboard;
};

/* What somebody entered for a light probe by hand is kept when the lightmaps are made again. */
struct s_saved_light_probe
{
	real_point3d sample_point;
	real_rgb_color color_tint;
	real_vector3d bump_direction;
	real_vector3d rotation_axis;
	real rotation_speed;
	long procedural_override;
	real_vector3d procedural_parameter0;
	real_vector4d procedural_parameter1;
	real red_coefficients[k_light_probe_coefficient_count];
	real green_coefficients[k_light_probe_coefficient_count];
	real blue_coefficients[k_light_probe_coefficient_count];
	word flags;
	word pad;
};

/* A cube map with radiances, laid out as a cross in one bitmap, and an iterator over its pixels. */
class c_hdr_cube_map
{
public:
	enum
	{
		k_face_count = 6
	};

	c_hdr_cube_map(long dimension);

	void begin()
	{
		m_face_index = NONE;
		m_u_index = NONE;
		m_v_index = NONE;
	}

	bool next();
	void get_vector(real_vector3d *vector) const;

	long get_pixel_count() const
	{
		return k_face_count * m_dimension * m_dimension;
	}

	long get_pixel_index() const
	{
		return (m_face_index * m_dimension + m_v_index) * m_dimension + m_u_index;
	}

	real_rgb_radiance *get_pixel()
	{
		return &m_pixels[3 * m_dimension * (m_v_index + m_face_positions[m_face_index].y) + m_u_index + m_face_positions[m_face_index].x];
	}

	long m_dimension;
	c_lightmap_vector<real_rgb_radiance> m_pixels;
	real_vector3d m_face_normals[k_face_count];
	real_vector3d m_face_axes[k_face_count];
	point2d m_face_positions[k_face_count];
	long m_face_index;
	long m_u_index;
	long m_v_index;
	real m_u;
	real m_v;
	real_vector3d m_other_face_axis;
};

struct s_structure_bsp_marker
{
	char name[32];
	real_quaternion rotation;
	real_point3d position;
};

/* the points of a structure that get light probes */
struct scenario_structure_bsp_lighting
{
	tag_reference structure_bsp;
	tag_block lighting_points;                       /* real_point3d */
};

/* ---------- prototypes */

static bool vertex_buffer_new(rasterizer_vertex_buffer *vertex_buffer, rasterizer_vertex_declaration const *declaration, long count, long actual_vertex_offset_bytes, long default_vertex_offset_bytes, bool cpu_access, void const *vertex_data, long vertex_data_size, long flags);
static bool vertex_buffer_is_prebuilt(void);
static void vertex_buffer_delete(rasterizer_vertex_buffer *vertex_buffer);
static bool vertex_buffer_lock(rasterizer_vertex_buffer *vertex_buffer, long first_vertex_index, long vertex_count, void **data, long *data_size);
static bool vertex_buffer_unlock(rasterizer_vertex_buffer *vertex_buffer);
static void render_lightmaps(char const *scenario_name, char const *bsp_name);

/* ---------- globals */

s_lightmap_statistics global_lightmap_statistics;
s_lightmap_control global_lightmap_control;

static s_lightmap_quality_setting const lightmap_quality_settings[] =
{
	{"checkerboard", 1, 1, false, 10000, false, 1.0f, true},
	{"cuban", 1, 1, false, 50000, false, 1.0f, false},
	{"draft_low", 1, NONE, true, 5000000, false, 1.0f, false},
	{"draft_medium", 2, NONE, true, 10000000, false, 2.0f, false},
	{"draft_high", 2, NONE, true, 1500000, false, 3.5f, false},
	{"draft_super", 2, NONE, true, 20000000, false, 4.0f, false},
	{"direct_only", 1, 0, false, 100000, true, 1.0f, false},
	{"low", 1, 3, false, 5000000, false, 1.0f, false},
	{"medium", 2, 5, false, 10000000, false, 2.0f, false},
	{"high", 2, 8, false, 15000000, false, 4.0f, false},
	{"super", 4, 8, false, 20000000, false, 4.0f, false}
};

/* tool draws nothing, so it needs no vertex buffers */
geometry_vertex_buffer_interface const lightmap_vertex_buffer_interface =
{
	vertex_buffer_is_prebuilt,
	vertex_buffer_new,
	vertex_buffer_delete,
	vertex_buffer_lock,
	vertex_buffer_unlock
};

static array_template<s_saved_light_probe> saved_light_probes;

/* ---------- code */

static bool vertex_buffer_is_prebuilt(void)
{
	return true;
}

static bool vertex_buffer_new(rasterizer_vertex_buffer *vertex_buffer, rasterizer_vertex_declaration const *declaration, long count, long actual_vertex_offset_bytes, long default_vertex_offset_bytes, bool cpu_access, void const *vertex_data, long vertex_data_size, long flags)
{
	return true;
}

static void vertex_buffer_delete(rasterizer_vertex_buffer *vertex_buffer)
{
}

static bool vertex_buffer_lock(rasterizer_vertex_buffer *vertex_buffer, long first_vertex_index, long vertex_count, void **data, long *data_size)
{
	return true;
}

static bool vertex_buffer_unlock(rasterizer_vertex_buffer *vertex_buffer)
{
	return true;
}

void render_render_model_lightmaps(char const *name)
{
	long source_index;
	long render_model_index;

	printf("lightmapping render model %s...\n", name);
	c_compressed_euler_angles2d::build_table();
	geometry_vertex_buffer_interface_set(&lightmap_vertex_buffer_interface);
	game_state_initialize();
	random_math_initialize();
	initialize_render_model_lightmap_globals();
	random_seed_allow_use();
	set_random_seed(k_lightmap_random_seed);

	source_index = tag_load(RENDER_MODEL_DEFINITION_TAG, name, 0);
	tag_orphan(source_index);
	render_model_index = tag_load(RENDER_MODEL_DEFINITION_TAG, name, FLAG(_tag_load_for_editing_bit) | FLAG(_tag_load_fail_silently_bit) | FLAG(_tag_load_without_children_bit));
	if (render_model_index == NONE || !create_render_model_lightmap_bitmap_groups(name))
	{
		printf("ERROR: couldn't load render model %s (or bitmap)\n", name);
	}
	else if (!tool_can_save_tag(render_model_index, true))
	{
		printf("ERROR: tags can't be saved (sure you checked them out]\n");
	}
	else
	{
		for (long level_of_detail = 5; level_of_detail >= 0; level_of_detail--)
		{
			render_render_model_level_of_detail_lightmaps(source_index, render_model_index, level_of_detail);
		}
		tag_save(render_model_index);
	}
}

void generate_render_model_lightmaps(char **arguments)
{
	render_render_model_lightmaps(arguments[0]);
}

void c_lightmap_log::begin()
{
	char date_and_time[1024];
	s_system_memory_information memory_information;

	m_log_file = fopen("lightmap.log", "w+");
	m_last_update_time = m_start_time = system_milliseconds();
	system_get_date_and_time(date_and_time, sizeof(date_and_time), false);
	fprintf(m_log_file, "Lightmap job started at %s\n", date_and_time);
	error(_error_silent, "Lightmap job started at %s\n", date_and_time);
	system_memory_information_get(&memory_information);
	m_initial_memory_used = memory_information.total - memory_information.free;
}

void c_lightmap_log::end()
{
	update("", true);
	fflush(m_log_file);
	fclose(m_log_file);
	m_log_file = NULL;
}

static void get_parameters_from_structure_lightmap(structure_lightmap const *lightmap)
{
	global_lightmap_control.search_distance_lower_bound = lightmap->search_distance_lower_bound == 0.0f ? 1.0f : lightmap->search_distance_lower_bound;
	global_lightmap_control.search_distance_upper_bound = lightmap->search_distance_upper_bound == 0.0f ? 1.0f : lightmap->search_distance_upper_bound;
	global_lightmap_control.luminels_per_world_unit = lightmap->luminels_per_world_unit == 0.0f ? 3.0f : lightmap->luminels_per_world_unit;
	global_lightmap_control.output.white_reference = lightmap->output_white_reference == 0.0f ? 1.0f : lightmap->output_white_reference;
	global_lightmap_control.output.black_reference = lightmap->output_black_reference == 0.0f ? 0.0f : lightmap->output_black_reference;
	global_lightmap_control.output.schlick_parameter = lightmap->output_schlick_parameter == 0.0f ? 4.5f : lightmap->output_schlick_parameter;
	global_lightmap_control.diffuse_map_scale = lightmap->diffuse_map_scale == 0.0f ? 1.5f : lightmap->diffuse_map_scale;
	global_lightmap_control.sun_scale = lightmap->sun_scale == 0.0f ? 100.0f : lightmap->sun_scale;
	global_lightmap_control.sky_scale = lightmap->sky_scale == 0.0f ? 1.0f : lightmap->sky_scale;
	global_lightmap_control.indirect_scale = lightmap->indirect_scale == 0.0f ? 1.0f : lightmap->indirect_scale;
	global_lightmap_control.prt_scale = lightmap->prt_scale == 0.0f ? 1.0f : lightmap->prt_scale;
	global_lightmap_control.surface_light_scale = lightmap->surface_light_scale == 0.0f ? 1.0f : lightmap->surface_light_scale;
	global_lightmap_control.scenario_light_scale = lightmap->scenario_light_scale == 0.0f ? 1.0f : lightmap->scenario_light_scale;
}

void initialize_lightmap_globals(bool verbose)
{
	global_lightmap_control.photon_count = 0;
	global_lightmap_control.monte_carlo_theta_sample_count = 0;
	global_lightmap_control.monte_carlo_phi_sample_count = 0;
	global_lightmap_control.pixel_sample_count = 1;
	global_lightmap_control.input.white_reference = 1.0f;
	global_lightmap_control.output.white_reference = 1.0f;
	global_lightmap_control.input.black_reference = 0.0f;
	global_lightmap_control.output.black_reference = 0.0f;
	global_lightmap_control.input.schlick_parameter = 4.5f;
	global_lightmap_control.output.schlick_parameter = 4.5f;
	global_lightmap_control.global_diffuse_reflection = 0.95f;
	global_lightmap_control.search_distance_lower_bound = 1.0f;
	global_lightmap_control.search_distance_upper_bound = 1.0f;
	global_lightmap_control.radiance_estimate_photon_count = 250;
	global_lightmap_control.radiance_estimate_minimum_photon_count = 5;
	global_lightmap_control.diffuse_map_scale = 1.5f;
	global_lightmap_control.unknown68 = 0;
	global_lightmap_control.unknown64 = 1;
	global_lightmap_control.unknown94 = 0;
	global_lightmap_control.store_direct_photons = false;
	global_lightmap_control.error_report = match_new(THIS_FILE, 203, error_report_state)(verbose);
	global_lightmap_control.disable_scenario_lights = false;
	global_lightmap_control.disable_glowing_surfaces = false;
	global_lightmap_control.disable_sky_lights = false;
	global_lightmap_control.disable_scenery = false;
	global_lightmap_control.unknown104 = false;
	global_lightmap_control.unknown105 = false;
	global_lightmap_control.add_debug_points = false;
	global_lightmap_control.show_photons = false;
	global_lightmap_control.checkerboard = false;
	global_lightmap_control.slave_index = NONE;
	global_lightmap_control.slave_count = 0;
	global_lightmap_control.light_probes_only = false;
	csmemset(global_lightmap_control.culled_cluster_bit_vector, 0, sizeof(global_lightmap_control.culled_cluster_bit_vector));
	csmemset(global_lightmap_control.unlit_cluster_bit_vector, 0, sizeof(global_lightmap_control.unlit_cluster_bit_vector));
	csmemset(&global_lightmap_statistics, 0, sizeof(global_lightmap_statistics));
	global_lightmap_control.all_clusters_lit = false;
	global_lightmap_control.unknown1a0 = false;
	global_lightmap_control.sun_distance = 2048.0f;
}

static bool load_scenario(char const *scenario_name)
{
	bool loaded = false;
	game_options options;

	game_initialize();
	tag_set_progress_callback(NULL);
	game_options_new(&options);
	options.game_mode = _game_mode_tool;
	csstrnzcpy(options.scenario_path, scenario_name, sizeof(options.scenario_path));
	tag_set_progress_callback(NULL);
	if (main_game_load_map(&options))
	{
		game_initialize_for_new_map(&options);
		game_create_objects();
		loaded = true;
	}

	return loaded;
}

static void build_all_sky_lights()
{
	long sky_count = global_scenario_get()->sky_references.count;

	for (long sky_index = 0; sky_index < sky_count; sky_index++)
	{
		tag_reference const *sky = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->sky_references, sky_index, tag_reference const);

		build_sky_lights(sky_index, sky->index);
	}
}

static void set_lightmap_quality(char const *quality_setting)
{
	unsigned long setting_index;

	for (setting_index = 0; setting_index < NUMBEROF(lightmap_quality_settings); setting_index++)
	{
		if (strcmp(lightmap_quality_settings[setting_index].name, quality_setting) == 0)
		{
			break;
		}
	}

	if (setting_index == NUMBEROF(lightmap_quality_settings))
	{
		error(_error_silent, "invalid quality setting!\nmust be one of the following:\n");
		for (setting_index = 0; setting_index < NUMBEROF(lightmap_quality_settings); setting_index++)
		{
			printf("\"%s\"\n", lightmap_quality_settings[setting_index].name);
		}
		exit(-1);
	}

	global_lightmap_control.photon_count = lightmap_quality_settings[setting_index].photon_count;
	global_lightmap_control.monte_carlo_theta_sample_count = lightmap_quality_settings[setting_index].monte_carlo_theta_sample_count;
	global_lightmap_control.monte_carlo_phi_sample_count = lightmap_quality_settings[setting_index].monte_carlo_theta_sample_count * 2;
	global_lightmap_control.pixel_sample_count = lightmap_quality_settings[setting_index].pixel_sample_count;
	global_lightmap_control.store_direct_photons = lightmap_quality_settings[setting_index].store_direct_photons;
	global_lightmap_control.radiance_estimate_scale = lightmap_quality_settings[setting_index].radiance_estimate_scale;
	if (lightmap_quality_settings[setting_index].checkerboard)
	{
		global_lightmap_control.checkerboard = true;
	}
}

bool lightmap_quality_setting_is_valid(char const *quality_setting, bool show_hidden)
{
	match_assert(THIS_FILE, 1395, quality_setting);

	for (unsigned long setting_index = 0; setting_index < NUMBEROF(lightmap_quality_settings); setting_index++)
	{
		if (strcmp(lightmap_quality_settings[setting_index].name, quality_setting) == 0 && (show_hidden || !lightmap_quality_settings[setting_index].hidden))
		{
			return true;
		}
	}

	return false;
}

void lightmap_print_quality_settings(bool show_hidden)
{
	for (unsigned long setting_index = 0; setting_index < NUMBEROF(lightmap_quality_settings); setting_index++)
	{
		if (show_hidden || !lightmap_quality_settings[setting_index].hidden)
		{
			printf("\"%s\"\n", lightmap_quality_settings[setting_index].name);
		}
	}
}

c_hdr_cube_map::c_hdr_cube_map(long dimension) :
	m_dimension(dimension),
	m_pixels(12 * dimension * dimension, real_rgb_radiance())
{
	set_real_vector3d(&m_face_normals[0], 0.0f, 0.0f, 1.0f);
	set_real_vector3d(&m_face_normals[1], -1.0f, 0.0f, 0.0f);
	set_real_vector3d(&m_face_normals[2], 0.0f, 1.0f, 0.0f);
	set_real_vector3d(&m_face_normals[3], 1.0f, 0.0f, 0.0f);
	set_real_vector3d(&m_face_normals[4], 0.0f, 0.0f, -1.0f);
	set_real_vector3d(&m_face_normals[5], 0.0f, -1.0f, 0.0f);
	set_real_vector3d(&m_face_axes[0], 0.0f, -1.0f, 0.0f);
	set_real_vector3d(&m_face_axes[1], 0.0f, 0.0f, 1.0f);
	set_real_vector3d(&m_face_axes[2], 0.0f, 0.0f, 1.0f);
	set_real_vector3d(&m_face_axes[3], 0.0f, 0.0f, 1.0f);
	set_real_vector3d(&m_face_axes[4], 0.0f, 1.0f, 0.0f);
	set_real_vector3d(&m_face_axes[5], 0.0f, 0.0f, -1.0f);
	set_point2d(&m_face_positions[0], m_dimension, 0);
	set_point2d(&m_face_positions[1], 0, m_dimension);
	set_point2d(&m_face_positions[2], m_dimension, m_dimension);
	set_point2d(&m_face_positions[3], 2 * m_dimension, m_dimension);
	set_point2d(&m_face_positions[4], m_dimension, 2 * m_dimension);
	set_point2d(&m_face_positions[5], m_dimension, 3 * m_dimension);
}

/* Goes on to the next pixel; false behind the last one. */
bool c_hdr_cube_map::next()
{
	bool done = false;

	if (m_face_index == NONE)
	{
		m_face_index = 0;
		m_u_index = 0;
		m_v_index = 0;
		m_v = m_u = 0.5f / m_dimension * 2.0f - 1.0f;
		cross_product3d(&m_face_normals[m_face_index], &m_face_axes[m_face_index], &m_other_face_axis);
		normalize3d(&m_other_face_axis);
	}
	else
	{
		m_u_index++;
		if (m_u_index == m_dimension)
		{
			m_u_index = 0;
			m_v_index++;
			if (m_v_index == m_dimension)
			{
				real_vector3d const *normal;
				real_vector3d const *axis;

				m_v_index = 0;
				m_face_index++;
				if (m_face_index == k_face_count)
				{
					done = true;
				}

				/* behind the last face this reads the axes, as the original does */
				normal = &m_face_normals[m_face_index];
				axis = &m_face_axes[m_face_index];
				cross_product3d(normal, axis, &m_other_face_axis);
				normalize3d(&m_other_face_axis);
			}
			m_v = (m_v_index + 0.5f) / m_dimension * 2.0f - 1.0f;
		}
		m_u = (m_u_index + 0.5f) / m_dimension * 2.0f - 1.0f;
	}

	return !done;
}

void c_hdr_cube_map::get_vector(real_vector3d *vector) const
{
	real u = m_u_index / (real)(m_dimension - 1) * 2.0f - 1.0f;
	real v = m_v_index / (real)(m_dimension - 1) * 2.0f - 1.0f;

	switch (m_face_index)
	{
	case 0:
		vector->i = u;
		vector->j = v;
		vector->k = 1.0f;
		break;
	case 3:
		vector->i = 1.0f;
		vector->j = -u;
		vector->k = -v;
		break;
	case 2:
		vector->i = u;
		vector->j = 1.0f;
		vector->k = -v;
		break;
	case 5:
		vector->i = u;
		vector->j = -1.0f;
		vector->k = v;
		break;
	case 4:
		vector->i = u;
		vector->j = -v;
		vector->k = -1.0f;
		break;
	case 1:
		vector->i = -1.0f;
		vector->j = u;
		vector->k = -v;
		break;
	}
	normalize3d(vector);
}

void print_lightmap_statistics()
{
	double raytest_count = global_lightmap_statistics.sun_raytest_count + global_lightmap_statistics.point_light_raytest_count + global_lightmap_statistics.surface_light_raytest_count + global_lightmap_statistics.indirect_radiance_raytest_count;
	double total_raytest_count = raytest_count;

	total_raytest_count += global_lightmap_statistics.find_photons_raytest_count;
	total_raytest_count += global_lightmap_statistics.photon_raytest_count;
	total_raytest_count += 1.0;
	raytest_count += 1.0;
	error(_error_silent, "--------- lightmap stats ---------");
	error(_error_silent, "photons cast:\t\t\t%.0f", global_lightmap_statistics.photon_count);
	error(_error_silent, "raytests from photons:\t\t%.0f (%3.2f)", global_lightmap_statistics.photon_raytest_count, (global_lightmap_statistics.photon_raytest_count * 100.0) * (1.0 / total_raytest_count));
	error(_error_silent, "calls to find_photons:\t\t%.0f", global_lightmap_statistics.find_photons_count);
	error(_error_silent, "raytests from find_photons:\t%.0f (%3.2f)", global_lightmap_statistics.find_photons_raytest_count, (global_lightmap_statistics.find_photons_raytest_count * 100.0) * (1.0 / total_raytest_count));
	error(_error_silent, "calls to compute_light_value:\t%.0f", global_lightmap_statistics.compute_light_value_count);
	error(_error_silent, "sun tests:\t\t\t%.0f", global_lightmap_statistics.sun_test_count);
	error(_error_silent, "sun raytests:\t\t\t%.0f (%3.2f)", global_lightmap_statistics.sun_raytest_count, (global_lightmap_statistics.sun_raytest_count * 100.0) * (1.0 / raytest_count));
	error(_error_silent, "point light tests:\t\t%.0f", global_lightmap_statistics.point_light_test_count);
	error(_error_silent, "point light raytests:\t\t%.0f (%3.2f)", global_lightmap_statistics.point_light_raytest_count, (global_lightmap_statistics.point_light_raytest_count * 100.0) * (1.0 / raytest_count));
	error(_error_silent, "surface light tests:\t\t%.0f", global_lightmap_statistics.surface_light_test_count);
	error(_error_silent, "surface light raytests:\t\t%.0f (%3.2f)", global_lightmap_statistics.surface_light_raytest_count, (global_lightmap_statistics.surface_light_raytest_count * 100.0) * (1.0 / raytest_count));
	error(_error_silent, "indirect radiance raytests:\t%.0f (%3.2f)", global_lightmap_statistics.indirect_radiance_raytest_count, (global_lightmap_statistics.indirect_radiance_raytest_count * 100.0) * (1.0 / raytest_count));
}

/* The clusters that a marker can see get lightmaps; the cluster of the marker always gets light. */
static void mark_visible_clusters(real_point3d const *point, bool only_potentially_visible)
{
	structure_bsp const *structure_bsp = global_structure_bsp_get();
	location location;

	scenario_location_from_point(&location, point);
	if (location.cluster_index == NONE)
	{
		printf("error: cluster marker didn't land in a cluster!\n");
	}
	else
	{
		unsigned long const *cluster_pvs = structure_bsp_get_cluster_pvs(structure_bsp, location.cluster_index);
		long cluster_count = structure_bsp->clusters.count;

		BIT_VECTOR_SET_FLAG(global_lightmap_control.unlit_cluster_bit_vector, location.cluster_index, false);
		for (long cluster_index = 0; cluster_index < cluster_count; cluster_index++)
		{
			if (BIT_VECTOR_TEST_FLAG(cluster_pvs, cluster_index))
			{
				BIT_VECTOR_SET_FLAG(global_lightmap_control.culled_cluster_bit_vector, cluster_index, false);
				if (only_potentially_visible)
				{
					BIT_VECTOR_SET_FLAG(global_lightmap_control.unlit_cluster_bit_vector, cluster_index, false);
				}
			}
		}
	}
}

static void delete_unneeded_tags()
{
	printf("deleting unneeded tags...");

	unsigned long const group_tags[] = {'effe', 'wphi', 'unhi', 'part', 'pmov', 'snd!', 'lsnd', 'phmo'};
	long group_tag_count = NUMBEROF(group_tags);

	for (long group_index = 0; group_index < group_tag_count; group_index++)
	{
		tag_iterator iterator;
		long tag_index;

		tag_iterator_new(&iterator, group_tags[group_index]);
		for (tag_index = tag_iterator_next(&iterator); tag_index != NONE; tag_index = tag_iterator_next(&iterator))
		{
			tag_unload(tag_index);
		}
	}
	printf("done!\n");
}

static bool lightmap_tags_are_read_only()
{
	bool read_only;

	if (global_lightmap_control.slave_index == NONE)
	{
		read_only = !tool_can_save_tag(global_lightmap_control.output_bitmap_group.m_tag_index, false) || !tool_can_save_tag(global_lightmap_control.editable_structure_lightmap.m_tag_index, false);
	}
	else
	{
		read_only = !tool_can_save_tag(global_lightmap_control.radiance_bitmap_group.m_tag_index, false) || !tool_can_save_tag(global_lightmap_control.editable_structure_lightmap.m_tag_index, false);
	}

	return read_only;
}

void gather_lights()
{
	long scenery_count;

	if (!global_lightmap_control.disable_scenario_lights)
	{
		for (long light_index = lights_iterate_first_index(); light_index != NONE; light_index = lights_iterate_next_index(light_index))
		{
			light_datum const *light = light_get(light_index);

			if (light->scenario_light_index != NONE || light->object_attachment_index != NONE && object_get(light->attached_object_index)->object.object_identifier.get_type() == _object_type_scenery)
			{
				c_point_lightmap_light *lightmap_light = match_new(THIS_FILE, 1237, c_point_lightmap_light);

				if (lightmap_light->submit_light(light_index))
				{
					lightmap_add_light(lightmap_light);
				}
				else
				{
					match_delete(THIS_FILE, 1246, lightmap_light);
				}
			}
		}
	}

	build_structure_lights();
	scenery_count = global_scenario_get()->scenery.count;
	for (long scenery_object_index = 0; scenery_object_index < scenery_count; scenery_object_index++)
	{
		build_scenery_object_lights(scenery_object_index);
	}
}

/* The programs cannot use a bitmap that is larger than this. */
static void shrink_output_bitmaps()
{
	bitmap_group *group = bitmap_group_get(global_lightmap_control.editable_bitmap_group.m_tag_index);

	for (long bitmap_index = 0; bitmap_index < group->bitmaps.count; bitmap_index++)
	{
		bitmap_data const *bitmap = TAG_BLOCK_GET_ELEMENT(&group->bitmaps, bitmap_index, bitmap_data const);

		if (MAX(bitmap->width, bitmap->height) > k_maximum_lightmap_bitmap_size)
		{
			short scale = MAX(bitmap->width, bitmap->height) / k_maximum_lightmap_bitmap_size;
			bitmap_data *shrunken_bitmap;

			error(_error_silent, "### WARNING: shrinking a bitmap!");
			shrunken_bitmap = bitmap_shrink(bitmap, scale, 0, 2.2f, false, false);
			bitmap_group_remove_bitmap(group, bitmap_index);
			bitmap_group_insert_bitmap(group, bitmap_index, shrunken_bitmap);
			bitmap_delete(shrunken_bitmap);
		}
	}
}

/* Markers in the structure can restrict the lightmaps to the clusters around them. */
void compute_culled_clusters()
{
	structure_bsp const *structure_bsp = global_structure_bsp_get();
	long cull_marker_count = 0;
	long marker_count = structure_bsp->markers.count;

	csmemset(global_lightmap_control.culled_cluster_bit_vector, NONE, sizeof(global_lightmap_control.culled_cluster_bit_vector));
	csmemset(global_lightmap_control.unlit_cluster_bit_vector, NONE, sizeof(global_lightmap_control.unlit_cluster_bit_vector));
	global_lightmap_control.all_clusters_lit = false;

	for (long marker_index = 0; marker_index < marker_count; marker_index++)
	{
		s_structure_bsp_marker const *marker = TAG_BLOCK_GET_ELEMENT(&structure_bsp->markers, marker_index, s_structure_bsp_marker const);

		if (strcmp(marker->name, "lightmap_cull_pvs") == 0)
		{
			mark_visible_clusters(&marker->position, true);
			cull_marker_count++;
		}
		else if (strcmp(marker->name, "lightmap_cull") == 0)
		{
			mark_visible_clusters(&marker->position, false);
			cull_marker_count++;
		}
	}

	if (!cull_marker_count && !global_lightmap_control.checkerboard)
	{
		csmemset(global_lightmap_control.culled_cluster_bit_vector, 0, sizeof(global_lightmap_control.culled_cluster_bit_vector));
		csmemset(global_lightmap_control.unlit_cluster_bit_vector, 0, sizeof(global_lightmap_control.unlit_cluster_bit_vector));
		global_lightmap_control.all_clusters_lit = true;
	}
}

bool c_lightmap_editable_structure_lightmap::load(char const *name, unsigned long flags)
{
	m_tag_index = tag_loaded(STRUCTURE_LIGHTMAP_TAG, name);
	if (m_tag_index != NONE)
	{
		tag_orphan(m_tag_index);
	}
	m_tag_index = tag_load(STRUCTURE_LIGHTMAP_TAG, name, flags);

	return m_tag_index != NONE;
}

bool c_lightmap_editable_structure_lightmap::create_new(char const *name)
{
	m_tag_index = tag_new(STRUCTURE_LIGHTMAP_TAG, name);

	return m_tag_index != NONE;
}

__forceinline structure_lightmap *get_editable_structure_lightmap()
{
	return (structure_lightmap *)tag_get(STRUCTURE_LIGHTMAP_TAG, global_lightmap_control.editable_structure_lightmap.m_tag_index);
}

inline structure_lightmap_group *get_editable_structure_lightmap_group()
{
	return TAG_BLOCK_GET_ELEMENT(&get_editable_structure_lightmap()->groups, 0, structure_lightmap_group);
}

void save_light_probes()
{
	structure_lightmap_group const *group = get_editable_structure_lightmap_group();

	saved_light_probes.clear();
	if (group->lighting_environments.count > 0)
	{
	TAG_BLOCK_GET_ELEMENT(&group->lighting_environments, 0, structure_lightmap_lighting_environment const);
	for (long probe_index = 0; probe_index < group->lighting_environments.count; probe_index++)
	{
		s_saved_light_probe saved_probe;
		structure_lightmap_lighting_environment const *probe;

		csmemset(&saved_probe, 0, sizeof(saved_probe));
		probe = TAG_BLOCK_GET_ELEMENT(&group->lighting_environments, probe_index, structure_lightmap_lighting_environment const);
		saved_probe.sample_point = probe->sample_point;
		saved_probe.color_tint = probe->color_tint;
		saved_probe.bump_direction = probe->bump_direction;
		saved_probe.rotation_axis = probe->rotation_axis;
		saved_probe.rotation_speed = probe->rotation_speed;
		saved_probe.procedural_override = probe->procedural_override;
		saved_probe.procedural_parameter0 = probe->procedural_parameter0;
		saved_probe.procedural_parameter1 = probe->procedural_parameter1;
		saved_probe.flags = probe->flags;
		csmemcpy(saved_probe.red_coefficients, probe->red_coefficients, sizeof(saved_probe.red_coefficients));
		csmemcpy(saved_probe.green_coefficients, probe->green_coefficients, sizeof(saved_probe.green_coefficients));
		csmemcpy(saved_probe.blue_coefficients, probe->blue_coefficients, sizeof(saved_probe.blue_coefficients));

		saved_light_probes.new_element() = saved_probe;
	}
	}
}

/* Casts a few rays from the point: from inside of the geometry they hit the backs of triangles. */
bool lightmap_point_is_outside_geometry(real_point3d const *point, real_vector3d const *normal, real_vector3d const *geometric_normal)
{
	long solid_count = 0;

	if (global_lightmap_control.role != _lightmap_role_merge)
	{
		real_point3d position;

		point_from_line3d(point, geometric_normal, 0.001f, &position);
		for (long ray_index = 0; ray_index < 7; ray_index++)
		{
			real_vector3d direction;
			s_nu_grid_ray ray;
			s_nu_grid_hit hit;
			real_linear_rgb_color transmission;

			random_diffuse_vector(geometric_normal, &direction);
			lightmap_ray_new(&position, &direction, true, false, &ray);
			if (!lightmap_test_ray_with_transmission(NULL, &ray, &hit, &transmission) || dot_product3d(&direction, &hit.geometric_normal) > 0.0f)
			{
				solid_count++;
			}
		}
	}

	return solid_count <= 1;
}

/* The light that a point on a surface sends on, and the direction from which most of it comes. */
real_rgb_radiance *compute_light_value(long triangle_index, real_point3d const *point, real_vector3d const *normal, real_vector3d const *geometric_normal, real_rgb_radiance *result, long unused, real_vector3d *incident_direction)
{
	real_rgb_radiance radiance;
	real_point3d position;
	s_nu_grid_ray_origin ray_origin;

	*incident_direction = *global_zero_vector3d;
	radiance.red = radiance.green = radiance.blue = 0.0f;
	point_from_line3d(point, geometric_normal, k_light_probe_surface_offset, &position);
	global_lightmap_statistics.compute_light_value_count += 1.0;

	if (global_lightmap_control.add_debug_points)
	{
		static bool add_debug_report = true;
		static long debug_report_index;

		if (add_debug_report)
		{
			add_debug_report = false;
			debug_report_index = match_report_silent(THIS_FILE, 1025)(global_lightmap_control.error_report, "test", "test");
		}
		printf("added debug point\n");
		global_lightmap_control.error_report->add_vertex(debug_report_index, point, 0.01f, global_real_argb_blue);
	}

	if (global_lightmap_control.role != _lightmap_role_merge && lightmap_ray_origin_from_point(&position, &ray_origin))
	{
		if (global_lightmap_control.monte_carlo_theta_sample_count >= 0)
		{
			real_vector3d indirect_direction = *global_zero_vector3d;
			real_vector3d maximum_direction = *global_zero_vector3d;
			real maximum_magnitude = 0.0f;
			real indirect_magnitude;
			real direct_magnitude;
			real direction_scale;
			real_vector3d direction;
			long manager_count = global_lightmap_control.light_transport_managers.size();

			for (long manager_index = 0; manager_index < manager_count; manager_index++)
			{
				real_rgb_radiance light_radiance;
				real_vector3d light_direction;
				real magnitude;

				if (!global_lightmap_control.current_proxy)
				{
					printf("NO COMPUTE LIGHT VALUE OWNER!\n");
					exit(1);
				}
				global_lightmap_control.light_transport_managers[manager_index]->direct_radiance_at_point(global_lightmap_control.current_proxy, triangle_index, &position, normal, geometric_normal, &ray_origin, &light_radiance, &light_direction);
				magnitude = magnitude3d(&light_direction);
				if (magnitude > maximum_magnitude)
				{
					maximum_magnitude = magnitude;
					maximum_direction = light_direction;
				}
				radiance.red += light_radiance.red * global_lightmap_control.global_diffuse_reflection;
				radiance.green += light_radiance.green * global_lightmap_control.global_diffuse_reflection;
				radiance.blue += light_radiance.blue * global_lightmap_control.global_diffuse_reflection;
			}

			if (global_lightmap_control.monte_carlo_theta_sample_count > 0)
			{
				real_rgb_radiance light_radiance;
				real_vector3d light_direction;
				real_xyz_radiance xyz_radiance;

				monte_carlo_radiance_estimate(&position, normal, geometric_normal, &ray_origin, &light_radiance, &indirect_direction, &light_direction);
				rgb_radiance_to_xyz(&light_radiance, &xyz_radiance);
				scale_vector3d(&indirect_direction, xyz_radiance.y, &indirect_direction);
				if (magnitude3d(&light_direction) > maximum_magnitude)
				{
					maximum_direction = light_direction;
				}
				radiance.red += light_radiance.red * global_lightmap_control.global_diffuse_reflection;
				radiance.green += light_radiance.green * global_lightmap_control.global_diffuse_reflection;
				radiance.blue += light_radiance.blue * global_lightmap_control.global_diffuse_reflection;
			}

			indirect_magnitude = normalize3d(&indirect_direction);
			direct_magnitude = normalize3d(&maximum_direction);
			if (indirect_magnitude > direct_magnitude)
			{
				direction_scale = 0.5f;
				direction = indirect_direction;
			}
			else
			{
				/* the more one light stands out, the harder are the shadows of a bump map */
				direction_scale = 0.5f + MIN(0.5f, MAX(0.001f, direct_magnitude) / MAX(0.001f, indirect_magnitude));
				direction = maximum_direction;
			}
			scale_vector3d(&direction, direction_scale, incident_direction);
		}
		else
		{
			long manager_count = global_lightmap_control.light_transport_managers.size();

			for (long manager_index = 0; manager_index < manager_count; manager_index++)
			{
				real_rgb_radiance indirect_radiance;

				if (!global_lightmap_control.current_proxy)
				{
					printf("NO COMPUTE LIGHT VALUE OWNER!\n");
					exit(1);
				}
				global_lightmap_control.light_transport_managers[manager_index]->indirect_radiance_estimate(global_lightmap_control.current_proxy, &position, normal, &indirect_radiance);
				radiance.red += indirect_radiance.red * global_lightmap_control.global_diffuse_reflection;
				radiance.green += indirect_radiance.green * global_lightmap_control.global_diffuse_reflection;
				radiance.blue += indirect_radiance.blue * global_lightmap_control.global_diffuse_reflection;
			}
		}
	}

	result->red = radiance.red;
	result->green = radiance.green;
	result->blue = radiance.blue;

	return result;
}

long dispose_light_transport_managers()
{
	long manager_count = global_lightmap_control.light_transport_managers.size();

	for (long manager_index = 0; manager_index < manager_count; manager_index++)
	{
		match_delete(THIS_FILE, 1327, global_lightmap_control.light_transport_managers[manager_index]);
	}
	global_lightmap_control.light_transport_managers.clear();

	return 0;
}

/* Renders what a point sees into a cube map and finds the spherical harmonics that come closest to it. */
static void compute_light_probe(real_point3d const *point, real *red_coefficients, real *green_coefficients, real *blue_coefficients, real_vector3d *mean_direction, real_rgb_radiance *mean_radiance, char const *name)
{
	long theta_sample_count = global_lightmap_control.monte_carlo_theta_sample_count;
	long phi_sample_count = global_lightmap_control.monte_carlo_phi_sample_count;
	real total_solid_angle = 0.0f;
	real total_brightness = 0.0f;
	long pixel_count = 0;
	s_nu_grid_ray_origin ray_origin;

	global_lightmap_control.monte_carlo_theta_sample_count = k_light_probe_theta_sample_count;
	global_lightmap_control.monte_carlo_phi_sample_count = k_light_probe_phi_sample_count;
	csmemset(red_coefficients, 0, k_light_probe_coefficient_count * sizeof(real));
	csmemset(green_coefficients, 0, k_light_probe_coefficient_count * sizeof(real));
	csmemset(blue_coefficients, 0, k_light_probe_coefficient_count * sizeof(real));
	set_real_vector3d(mean_direction, 0.0f, 0.0f, 0.0f);
	mean_radiance->red = mean_radiance->green = mean_radiance->blue = 0.0f;

	if (lightmap_ray_origin_from_point(point, &ray_origin))
	{
		c_hdr_cube_map cube_map(k_light_probe_cube_map_dimension);
		char description[256];
		char filename[40];
		real average_brightness;
		real exposure;
		real normalization;
		real_matrix3x3 rotation;
		real scaled_coefficients[k_light_probe_coefficient_count];
		FILE *file;
		long coefficient_index;

		cube_map.begin();
		sprintf(description, "building HDR cubemap %s", name);
		lightmap_progress_new(description);
		while (cube_map.next())
		{
			real_vector3d vector;
			real_rgb_radiance radiance;
			real_linear_rgb_color transmission;
			s_nu_grid_ray ray;
			s_nu_grid_hit hit;

			if (cube_map.get_pixel_index() % 10 == 0)
			{
				lightmap_progress_update(cube_map.get_pixel_index(), cube_map.get_pixel_count());
			}

			cube_map.get_vector(&vector);
			lightmap_ray_new(point, &vector, true, false, &ray);
			if (lightmap_test_ray_with_transmission(&ray_origin, &ray, &hit, &transmission))
			{
				if (hit.type != _nu_grid_hit_type_sky)
				{
					if (!global_lightmap_control.checkerboard)
					{
						real_point3d surface_point;
						real_vector3d incident_direction;
						real_linear_rgb_color reflectance;
						real_xyz_radiance xyz_radiance;
						long manager_count;

						point_from_line3d(&hit.position, &hit.geometric_normal, k_light_probe_surface_offset, &surface_point);
						global_lightmap_control.current_proxy = hit.element->get_owner();
						compute_light_value(hit.triangle_index, &surface_point, &hit.normal, &hit.geometric_normal, &radiance, 0, &incident_direction);
						lightmap_hit_get_reflectance(&hit, &reflectance, 0.5f);
						scale_reflectance(&reflectance, lightmap_hit_get_diffuse_scale(&hit));
						global_lightmap_control.current_proxy = NULL;
						reflectance.red *= global_lightmap_control.global_diffuse_reflection;
						reflectance.green *= global_lightmap_control.global_diffuse_reflection;
						reflectance.blue *= global_lightmap_control.global_diffuse_reflection;
						radiance.red *= reflectance.red;
						radiance.green *= reflectance.green;
						radiance.blue *= reflectance.blue;
						rgb_radiance_to_xyz(&radiance, &xyz_radiance);
						if (xyz_radiance.x + xyz_radiance.y + xyz_radiance.z > 0.0f)
						{
							scale_xyz_radiance(&xyz_radiance, global_lightmap_control.indirect_scale);
						}
						xyz_radiance_to_rgb(&xyz_radiance, &radiance);

						/* and the lights themselves, which are in no lightmap */
						manager_count = global_lightmap_control.light_transport_managers.size();
						for (long manager_index = 0; manager_index < manager_count; manager_index++)
						{
							real_rgb_radiance light_radiance;

							global_lightmap_control.light_transport_managers[manager_index]->prt_radiance_along_ray(&ray, &hit, &light_radiance);
							radiance.red += light_radiance.red;
							radiance.green += light_radiance.green;
							radiance.blue += light_radiance.blue;
						}
					}
					else
					{
						radiance.red = radiance.green = radiance.blue = 0.0f;
					}
				}
				else
				{
					long sun_light_count = global_lightmap_control.sun_lights.size();
					real_xyz_radiance xyz_radiance;

					sky_radiance_along_vector(lightmap_hit_get_sky_index(&hit), &vector, &radiance, true);
					rgb_radiance_to_xyz(&radiance, &xyz_radiance);
					if (xyz_radiance.x + xyz_radiance.y + xyz_radiance.z > 0.0f)
					{
						scale_xyz_radiance(&xyz_radiance, global_lightmap_control.sky_scale);
					}
					xyz_radiance_to_rgb(&xyz_radiance, &radiance);
					for (long sun_light_index = 0; sun_light_index < sun_light_count; sun_light_index++)
					{
						real_rgb_radiance sun_radiance;

						global_lightmap_control.sun_lights[sun_light_index]->prt_radiance_along_ray(&ray, &hit, &sun_radiance);
						radiance.red += sun_radiance.red;
						radiance.green += sun_radiance.green;
						radiance.blue += sun_radiance.blue;
					}
				}
			}
			else
			{
				radiance.red = radiance.green = radiance.blue = 0.0f;
			}

			*cube_map.get_pixel() = radiance;
			pixel_count++;
			total_brightness += radiance.blue * 0.11f + radiance.green * 0.59f + radiance.red * 0.3f;
		}
		lightmap_progress_done();

		average_brightness = total_brightness / pixel_count;
		exposure = average_brightness > 0.0001f ? k_light_probe_average_radiance / average_brightness : 0.0f;

		cube_map.begin();
		sprintf(description, "Finding SH Coefficients %s", name);
		lightmap_progress_new(description);
		while (cube_map.next())
		{
			real_vector3d vector;
			real_vector3d weighted_vector;
			real_rgb_radiance radiance;
			real_xyz_radiance xyz_radiance;
			real basis[k_light_probe_coefficient_count];
			real u;
			real v;
			real solid_angle;
			real distance_squared;
			real weight;
			real swap;

			if (cube_map.get_pixel_index() % 10 == 0)
			{
				lightmap_progress_update(cube_map.get_pixel_index(), cube_map.get_pixel_count());
			}

			cube_map.get_vector(&vector);
			radiance = *cube_map.get_pixel();
			rgb_radiance_to_xyz(&radiance, &xyz_radiance);
			if (xyz_radiance.x + xyz_radiance.y + xyz_radiance.z > 0.0f)
			{
				scale_xyz_radiance(&xyz_radiance, exposure);
			}
			xyz_radiance_to_rgb(&xyz_radiance, &radiance);
			*cube_map.get_pixel() = radiance;

			/* pixels near a corner of the cube cover less of the sphere */
			u = cube_map.m_u_index / (real)(cube_map.m_dimension - 1) * 2.0f - 1.0f;
			v = cube_map.m_v_index / (real)(cube_map.m_dimension - 1) * 2.0f - 1.0f;
			distance_squared = v * v + u * u + 1.0f;
			solid_angle = 4.0f / (square_root(distance_squared) * distance_squared);
			total_solid_angle += solid_angle;

			rgb_radiance_to_xyz(&radiance, &xyz_radiance);
			weight = xyz_radiance.y * solid_angle;
			weighted_vector = vector;
			weighted_vector.i *= weight;
			weighted_vector.j *= weight;
			weighted_vector.k *= weight;
			mean_direction->i += weighted_vector.i;
			mean_direction->j += weighted_vector.j;
			mean_direction->k += weighted_vector.k;
			mean_radiance->red += radiance.red * solid_angle;
			mean_radiance->green += radiance.green * solid_angle;
			mean_radiance->blue += radiance.blue * solid_angle;

			/* the game's third axis is the second of the harmonics */
			swap = vector.j;
			vector.j = vector.k;
			vector.k = swap;
			sh_eval_direction(basis, k_light_probe_harmonics_order, &vector);
			for (coefficient_index = 0; coefficient_index < k_light_probe_coefficient_count; coefficient_index++)
			{
				red_coefficients[coefficient_index] += basis[coefficient_index] * radiance.red * solid_angle;
				green_coefficients[coefficient_index] += basis[coefficient_index] * radiance.green * solid_angle;
				blue_coefficients[coefficient_index] += basis[coefficient_index] * radiance.blue * solid_angle;
			}
		}
		lightmap_progress_done();

		normalization = 1.0f / total_solid_angle;
		for (coefficient_index = 0; coefficient_index < k_light_probe_coefficient_count; coefficient_index++)
		{
			red_coefficients[coefficient_index] *= normalization * 4.0f * _pi;
			green_coefficients[coefficient_index] *= normalization * 4.0f * _pi;
			blue_coefficients[coefficient_index] *= normalization * 4.0f * _pi;
		}
		mean_radiance->red *= normalization;
		mean_radiance->green *= normalization;
		mean_radiance->blue *= normalization;

		csmemset(&rotation, 0, sizeof(rotation));
		rotation.forward.i = 1.0f;
		rotation.left.k = 1.0f;
		rotation.up.j = 1.0f;
		sh_scale(scaled_coefficients, k_light_probe_harmonics_order, red_coefficients, 1.0f);
		sh_rotate(red_coefficients, k_light_probe_harmonics_order, &rotation, scaled_coefficients);
		sh_scale(scaled_coefficients, k_light_probe_harmonics_order, green_coefficients, 1.0f);
		sh_rotate(green_coefficients, k_light_probe_harmonics_order, &rotation, scaled_coefficients);
		sh_scale(scaled_coefficients, k_light_probe_harmonics_order, blue_coefficients, 1.0f);
		sh_rotate(blue_coefficients, k_light_probe_harmonics_order, &rotation, scaled_coefficients);

		if (normalize3d(mean_direction) == 0.0f)
		{
			set_real_vector3d(mean_direction, 0.0f, 0.0f, 1.0f);
		}

		sprintf(filename, "%s.float", name);
		file = fopen(filename, "wb");
		fwrite(&cube_map.m_pixels[0], sizeof(real_rgb_radiance), cube_map.m_pixels.size(), file);
		fclose(file);
	}

	global_lightmap_control.monte_carlo_theta_sample_count = theta_sample_count;
	global_lightmap_control.monte_carlo_phi_sample_count = phi_sample_count;
}

__forceinline void set_light_probe_geometries_active(bool active)
{
	long instance_count = global_lightmap_control.world_proxy->m_instanced_geometries.size();

	for (long instance_index = 0; instance_index < instance_count; instance_index++)
	{
		c_instanced_geometry_proxy *instanced_geometry = global_lightmap_control.world_proxy->m_instanced_geometries[instance_index];

		if (instanced_geometry && instanced_geometry->m_only_for_light_probes)
		{
			instanced_geometry->m_grid_element->set_active(active);
		}
	}
}

void compute_light_probes()
{
	structure_lightmap_group *group = get_editable_structure_lightmap_group();
	long lighting_count;
	long lighting_index;

	set_light_probe_geometries_active(true);
	if (global_lightmap_control.light_probes_only)
	{
		tag_block_resize(&group->lighting_environments, 0);
	}

	lighting_count = global_scenario_get()->structure_bsp_lighting.count;
	for (lighting_index = 0; lighting_index < lighting_count; lighting_index++)
	{
		scenario_structure_bsp_lighting const *lighting = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->structure_bsp_lighting, lighting_index, scenario_structure_bsp_lighting const);

		if (strcmp(global_lightmap_control.structure_bsp_reference->structure_bsp.name, lighting->structure_bsp.name) == 0)
		{
			break;
		}
	}

	if (lighting_index != lighting_count)
	{
		scenario_structure_bsp_lighting const *lighting = TAG_BLOCK_GET_ELEMENT(&global_scenario_get()->structure_bsp_lighting, lighting_index, scenario_structure_bsp_lighting const);
		long point_count = lighting->lighting_points.count;

		for (long point_index = 0; point_index < point_count; point_index++)
		{
			real_point3d const *point = TAG_BLOCK_GET_ELEMENT(&lighting->lighting_points, point_index, real_point3d const);
			char name[80];
			structure_lightmap_lighting_environment *probe;
			bool procedural;
			bool keep_coefficients;

			sprintf(name, "probe_%d", point_index);
			tag_block_add_element(&group->lighting_environments);
			probe = TAG_BLOCK_GET_ELEMENT(&group->lighting_environments, point_index, structure_lightmap_lighting_environment);
			probe->sample_point = *point;
			probe->specular_bitmap_index = NONE;
			procedural = false;
			keep_coefficients = false;

			for (long saved_probe_index = 0; saved_probe_index < saved_light_probes.count; saved_probe_index++)
			{
				s_saved_light_probe saved_probe = saved_light_probes.element(saved_probe_index);

				if (distance3d(&saved_probe.sample_point, &probe->sample_point) < k_light_probe_sample_point_tolerance)
				{
					probe->color_tint = saved_probe.color_tint;
					probe->bump_direction = saved_probe.bump_direction;
					probe->rotation_axis = saved_probe.rotation_axis;
					probe->rotation_speed = saved_probe.rotation_speed;
					probe->procedural_parameter0 = saved_probe.procedural_parameter0;
					probe->procedural_parameter1 = saved_probe.procedural_parameter1;
					probe->procedural_override = (short)saved_probe.procedural_override;
					probe->flags = saved_probe.flags;
					if (probe->procedural_override)
					{
						procedural = true;
					}
					if (TEST_FLAG(probe->flags, _light_probe_keep_coefficients_bit))
					{
						keep_coefficients = true;
						csmemcpy(probe->red_coefficients, saved_probe.red_coefficients, sizeof(probe->red_coefficients));
						csmemcpy(probe->green_coefficients, saved_probe.green_coefficients, sizeof(probe->green_coefficients));
						csmemcpy(probe->blue_coefficients, saved_probe.blue_coefficients, sizeof(probe->blue_coefficients));
					}
				}
			}

			if (!procedural && !keep_coefficients)
			{
				compute_light_probe(point, probe->red_coefficients, probe->green_coefficients, probe->blue_coefficients, &probe->mean_incoming_light_direction, (real_rgb_radiance *)&probe->incoming_light_intensity, name);
			}
		}
	}

	set_light_probe_geometries_active(false);
}

static void render_lightmaps(char const *scenario_name, char const *bsp_name)
{
	bool rendered_anything = false;

	geometry_vertex_buffer_interface_set(&lightmap_vertex_buffer_interface);
	c_compressed_euler_angles2d::build_table();
	global_lightmap_control.log.begin();
	global_lightmap_control.log.update("start", false);
	printf(
		"i'm going to render lightmaps for %s of %s, with %d photons and %d monte carlo samples per pixel.\r\nHit control-c now if this isn't right.",
		bsp_name,
		scenario_name,
		global_lightmap_control.photon_count,
		global_lightmap_control.monte_carlo_theta_sample_count == NONE ? 0 : global_lightmap_control.monte_carlo_theta_sample_count * global_lightmap_control.monte_carlo_phi_sample_count * global_lightmap_control.pixel_sample_count * global_lightmap_control.pixel_sample_count);

	if (load_scenario(scenario_name))
	{
		scenario *scenario = global_scenario_get();
		short structure_bsp_index;
		bool lightmap_references_changed = false;
		std::map<int, char *> changed_lightmap_names;

		global_lightmap_control.unknown1a0 = TEST_FLAG(scenario->flags, 6);
		for (structure_bsp_index = 0; structure_bsp_index < global_scenario_get()->structure_bsp_references.count; structure_bsp_index++)
		{
			scenario_structure_bsp_reference const *reference = TAG_BLOCK_GET_ELEMENT(&scenario->structure_bsp_references, structure_bsp_index, scenario_structure_bsp_reference const);
			char const *name = tag_name_strip_path(reference->structure_bsp.name);
			char lightmap_path[1024];
			long merged_bitmap_group_index;

			if (!name || csstricmp(bsp_name, "all") != 0 && strcmp(name, bsp_name) != 0)
			{
				continue;
			}

			merged_bitmap_group_index = NONE;
			global_lightmap_control.structure_bsp_reference = TAG_BLOCK_GET_ELEMENT(&scenario->structure_bsp_references, structure_bsp_index, scenario_structure_bsp_reference const);
			global_lightmap_control.world_proxy = match_new(THIS_FILE, 452, c_world_proxy);
			csnzprintf(lightmap_path, sizeof(lightmap_path), "%s_%s_lightmap", scenario_name, name);
			if (!scenario_switch_structure_bsp(structure_bsp_index))
			{
				printf("scenario_switch_structure_bsp(%d) failed!  no lightmaps for you!\n", structure_bsp_index);
				exit(-1);
			}
			if (!global_structure_bsp_get()->surface_references.count)
			{
				error(_error_log, "structure %s has no surface references\n(re-import to fix this)\n", tag_get_name(global_lightmap_control.structure_bsp_reference->structure_bsp.index));
				match_vassert(THIS_FILE, 465, false, "halt()");
			}
			printf("starting %s...\n", tag_get_name(global_lightmap_control.structure_bsp_reference->structure_bsp.index));

			if (!global_lightmap_control.light_probes_only)
			{
				if (global_lightmap_control.slave_index == NONE)
				{
					char bitmap_path[1024];
					char truecolor_bitmap_path[1024];

					csnzprintf(bitmap_path, sizeof(bitmap_path), "%s_%s_lightmap_bitmaps", scenario_name, name);
					csnzprintf(truecolor_bitmap_path, sizeof(truecolor_bitmap_path), "%s_%s_lightmap_truecolor_bitmaps", scenario_name, name);
					if (!global_lightmap_control.output_bitmap_group.load_and_nuke(bitmap_path))
					{
						printf("global_lightmap_control.output_bitmap_group.load_and_nuke(lightmap_bitmap_path) failed\n");
						exit(-1);
					}
					if (!global_lightmap_control.editable_bitmap_group.load_and_nuke(truecolor_bitmap_path))
					{
						printf("global_lightmap_control.editable_bitmap_group.load_and_nuke(lightmap_truecolor_bitmap_path) failed\n");
						exit(-1);
					}
				}
				else
				{
					char radiance_bitmap_path[1024];

					csnzprintf(radiance_bitmap_path, sizeof(radiance_bitmap_path), "%s_%s_lightmap_radiance_bitmaps_%d", scenario_name, name, global_lightmap_control.slave_index);

					bool created = global_lightmap_control.radiance_bitmap_group.create_new(radiance_bitmap_path);

					if (!created)
					{
						printf("global_lightmap_control.radiance_bitmap_group.create_new(lightmap_radiance_bitmap_path) failed\n");
						exit(-1);
					}
					bitmap_group_get(global_lightmap_control.radiance_bitmap_group.m_tag_index)->type = 4;
				}
			}
			else
			{
				char bitmap_path[1024];

				csnzprintf(bitmap_path, sizeof(bitmap_path), "%s_%s_lightmap_bitmaps", scenario_name, name);

				bool loaded = global_lightmap_control.output_bitmap_group.load(bitmap_path, FLAG(_tag_load_for_editing_bit));

				if (!loaded)
				{
					printf("\n\n\nERROR! lightprobes can only be generated on finished lightmaps!\nfile [%s] needs to be generated by the lightmapper!", bitmap_path);
					exit(0);
				}
			}

			if (global_lightmap_control.editable_structure_lightmap.load(lightmap_path, FLAG(_tag_load_for_editing_bit) | FLAG(_tag_load_without_children_bit)))
			{
				tag_block_resize(&get_editable_structure_lightmap()->errors, 0);
				save_light_probes();
				if (global_lightmap_control.role != _lightmap_role_merge && !global_lightmap_control.light_probes_only)
				{
					tag_block_resize(&get_editable_structure_lightmap()->groups, 0);
				}
			}
			else
			{
				bool created = global_lightmap_control.editable_structure_lightmap.create_new(lightmap_path);

				match_vassert(THIS_FILE, 543, created, "global_lightmap_control.editable_structure_lightmap.create_new(lightmap_tag_path) failed");
			}

			get_parameters_from_structure_lightmap(get_editable_structure_lightmap());
			compute_culled_clusters();
			if (lightmap_tags_are_read_only())
			{
				error(_error_silent, "### ERROR : lightmap/lightmap bitmap tags can't be saved!");
				continue;
			}

			tag_block_resize(&get_editable_structure_lightmap()->groups, 1);
			random_seed_allow_use();
			set_random_seed(k_lightmap_random_seed);
			global_lightmap_control.log.update("loading scenario", false);

			if (global_lightmap_control.role == _lightmap_role_merge)
			{
				merged_bitmap_group_index = merge_radiance_bitmaps(scenario_name, name, global_lightmap_control.slave_count);
				lightmap_progress_done();
			}

			add_structure_to_world_proxy(global_lightmap_control.world_proxy);
			lightmap_progress_new("building lights");
			gather_lights();
			lightmap_progress_done();

			printf("processing scenery objects\n");
			if (!global_lightmap_control.disable_scenery)
			{
				long scenery_count = global_scenario_get()->scenery.count;

				for (long scenery_object_index = 0; scenery_object_index < scenery_count; scenery_object_index++)
				{
					add_scenery_object_to_world_proxy(scenery_object_index, global_lightmap_control.world_proxy);
				}
				delete_unwanted_device_objects();
			}
			printf("done processing scenery objects\n");

			global_lightmap_control.world_proxy->m_structure_proxy->m_grid->build(true);
			global_lightmap_control.nu_grid = global_lightmap_control.world_proxy->m_structure_proxy->m_grid;
			build_all_sky_lights();
			if (global_lightmap_control.lights.empty())
			{
				error(_error_log, "no lights found - no photons to cast - no light to map!\ntalk to cuban if this isn't what you expect");
				exit(0);
			}
			global_lightmap_control.log.update("processing geometry", false);
			delete_unneeded_tags();

			if (global_lightmap_control.role != _lightmap_role_merge)
			{
				long manager_count;

				build_light_transport_managers();
				manager_count = global_lightmap_control.light_transport_managers.size();
				for (long manager_index = 0; manager_index < manager_count; manager_index++)
				{
					char description[80];

					csnzprintf(description, sizeof(description), "(manager %d of %d)", manager_index + 1, manager_count);
					global_lightmap_control.light_transport_managers[manager_index]->cast_photons(description);
				}
				global_lightmap_control.world_proxy->prepare_photon_maps();
				global_lightmap_control.log.update("casting photons", false);
			}

			if (global_lightmap_control.role != _lightmap_role_merge)
			{
				global_lightmap_control.world_proxy->compute_indirect_illumination_entries();
				global_lightmap_control.log.update("computing r.e. entries", false);
			}

			global_lightmap_control.world_proxy->prepare_rasterization();
			if (global_lightmap_control.role == _lightmap_role_none || global_lightmap_control.role == _lightmap_role_slave && global_lightmap_control.slave_index == 0 || global_lightmap_control.light_probes_only)
			{
				compute_light_probes();
			}

			if (!global_lightmap_control.light_probes_only)
			{
				lightmap_progress_new("rasterizing");
				global_lightmap_control.world_proxy->rasterize();
				global_lightmap_control.world_proxy->finish_rasterization();
				lightmap_progress_done();
				global_lightmap_control.log.update("rasterizing", false);
			}

			if (global_lightmap_control.role == _lightmap_role_slave)
			{
				global_lightmap_control.world_proxy->create_radiance_bitmaps(global_lightmap_control.radiance_bitmap_group.m_tag_index);
				if (!bitmap_group_allocate_pixels(bitmap_group_get(global_lightmap_control.radiance_bitmap_group.m_tag_index)))
				{
					printf("ERROR: lightmapper ran out of memory!  you sick bastard!\n");
					exit(-1);
				}
				global_lightmap_control.world_proxy->write_radiance_bitmaps(global_lightmap_control.radiance_bitmap_group.m_tag_index);
			}
			else if (global_lightmap_control.role == _lightmap_role_merge)
			{
				long unused = 0;

				match_assert(THIS_FILE, 743, merged_bitmap_group_index!=NONE);
				global_lightmap_control.world_proxy->read_radiance_bitmaps(merged_bitmap_group_index, &unused);
				tag_unload(merged_bitmap_group_index);
			}

			if (!global_lightmap_control.light_probes_only)
			{
				global_lightmap_control.world_proxy->write_truecolor_bitmaps(global_lightmap_control.editable_bitmap_group.m_tag_index);
				if (global_lightmap_control.role != _lightmap_role_slave)
				{
					shrink_output_bitmaps();
					global_lightmap_control.world_proxy->fill_invalid_vertices();
					global_lightmap_control.world_proxy->palettize();
				}
			}

			lightmap_progress_new("writing out to tag");
			if (!global_lightmap_control.light_probes_only)
			{
				global_lightmap_control.world_proxy->write_to_tag(global_lightmap_control.editable_structure_lightmap.m_tag_index);
			}
			global_lightmap_control.error_report->write_to_tag(false, &get_editable_structure_lightmap()->errors);
			lightmap_progress_done();

			if (!global_lightmap_control.light_probes_only)
			{
				long structure_checksum = global_structure_bsp_get()->import_info_checksum;

				get_editable_structure_lightmap_group()->structure_checksum = structure_checksum;
			}
			random_seed_disallow_use();

			if (global_lightmap_control.role != _lightmap_role_slave)
			{
				structure_lightmap_group *group;

				if (!global_lightmap_control.light_probes_only)
				{
					tag_save(global_lightmap_control.output_bitmap_group.m_tag_index);
				}
				group = get_editable_structure_lightmap_group();
				tag_reference_set(&group->bitmap_group, BITMAP_GROUP_TAG, tag_get_name(global_lightmap_control.output_bitmap_group.m_tag_index));
				if (global_lightmap_control.role == _lightmap_role_merge)
				{
					printf("lightmap merge succeeded, palettized and truecolor bitmaps outputted\n");
				}
			}
			else
			{
				tag_save(global_lightmap_control.radiance_bitmap_group.m_tag_index);
			}
			tag_save(global_lightmap_control.editable_structure_lightmap.m_tag_index);
			rendered_anything = true;

			if (strcmp(lightmap_path, global_lightmap_control.structure_bsp_reference->structure_lightmap.name) != 0)
			{
				lightmap_references_changed = true;
				changed_lightmap_names[structure_bsp_index] = (char *)match_malloc(THIS_FILE, 827, 256);
				if (changed_lightmap_names[structure_bsp_index])
				{
					csstrnzcpy(changed_lightmap_names[structure_bsp_index], lightmap_path, 256);
				}
			}
			debug_dump_out_of_memory("lightmaps.cpp", 833);

			dispose_light_transport_managers();
			match_delete(THIS_FILE, 840, global_lightmap_control.world_proxy);
		}

		if (lightmap_references_changed)
		{
			if (tool_can_save_tag(global_scenario_index, true))
			{
				long scenario_index;
				struct scenario *editable_scenario;

				tag_orphan(global_scenario_index);
				scenario_index = tag_load(SCENARIO_GROUP_TAG, scenario_name, 0);
				editable_scenario = (struct scenario *)tag_get(SCENARIO_GROUP_TAG, scenario_index);
				for (structure_bsp_index = 0; structure_bsp_index < editable_scenario->structure_bsp_references.count; structure_bsp_index++)
				{
					if (changed_lightmap_names.find(structure_bsp_index) != changed_lightmap_names.end())
					{
						scenario_structure_bsp_reference *reference = TAG_BLOCK_GET_ELEMENT(&editable_scenario->structure_bsp_references, structure_bsp_index, scenario_structure_bsp_reference);

						tag_reference_set(&reference->structure_lightmap, STRUCTURE_LIGHTMAP_TAG, changed_lightmap_names[structure_bsp_index]);
						debug_free(changed_lightmap_names[structure_bsp_index], THIS_FILE, 863);
					}
				}
				tag_save(scenario_index);
			}
			else
			{
				error(_error_silent, "###WARN: scenario is not writable and has bad lightmap references!");
				error(_error_silent, "###WARN: set the tag references in the scenario or lightmaps won't show up");
			}
		}
	}

	if (rendered_anything)
	{
		global_lightmap_control.log.end();
	}

	print_lightmap_statistics();
}

void generate_lightmaps_merge(char **arguments)
{
	long slave_count = atoi(arguments[2]);

	initialize_lightmap_globals(false);
	global_lightmap_control.role = _lightmap_role_merge;
	global_lightmap_control.slave_count = slave_count;
	render_lightmaps(arguments[0], arguments[1]);
}

void generate_lightmaps_slave(char **arguments)
{
	long slave_index = atoi(arguments[3]);
	long slave_count = atoi(arguments[4]);

	initialize_lightmap_globals(false);
	set_lightmap_quality(arguments[2]);
	global_lightmap_control.role = _lightmap_role_slave;
	if (slave_count < 2)
	{
		error(_error_log, "must have at least two slaves");
		exit(0);
	}
	if (slave_index < 0 || slave_index >= slave_count)
	{
		error(_error_log, "slave index must be >0 and less than the slave count");
		exit(0);
	}
	global_lightmap_control.slave_index = slave_index;
	global_lightmap_control.slave_count = slave_count;
	render_lightmaps(arguments[0], arguments[1]);
}

void generate_lightmaps(char **arguments)
{
	initialize_lightmap_globals(false);
	set_lightmap_quality(arguments[2]);
	global_lightmap_control.role = _lightmap_role_none;
	render_lightmaps(arguments[0], arguments[1]);
}

void generate_light_probes(char **arguments)
{
	initialize_lightmap_globals(false);
	set_lightmap_quality(arguments[2]);
	global_lightmap_control.role = _lightmap_role_none;
	global_lightmap_control.light_probes_only = true;
	render_lightmaps(arguments[0], arguments[1]);
}

void generate_lightmaps_debug(char **arguments)
{
	initialize_lightmap_globals(false);
	set_lightmap_quality(arguments[2]);
	global_lightmap_control.role = _lightmap_role_none;
	global_lightmap_control.slave_index = NONE;
	render_lightmaps(arguments[0], arguments[1]);
}
