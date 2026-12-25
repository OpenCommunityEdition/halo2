/* ---------- headers */

#include "cseries/cseries_platform.h"
#include "tool/tool.h"
#include "cseries/cseries_errors.h"
#include "cseries/cseries_windows.h"
#include "cseries/debug_memory.h"
#include "cseries/file_change_watch.h"
#include "cseries/progress.h"
#include "cseries/sort.h"
#include "errors/error_geometry_old.h"
#include "game/game.h"
#include "interface/terminal.h"
#include "main/console.h"
#include "main/main.h"
#include "shell/shell.h"
#include "sound/sound_definitions.h"
#include "tag_files/tag_file_index.h"
#include "tag_files/tag_files_xbox.h"
#include "tool/dump_tag_table.h"
#include "tool/fix_tag_group.h"
#include "tool/generate_vector_palette.h"
#include "tool/import_bitmaps.h"
#include "tool/import_camera_tracks.h"
#include "tool/import_damage_table.h"
#include "tool/import_text.h"
#include "tool/import_vertex_shaders.h"
#include "tool/import_windows_font.h"
#include "tool/lightmaps/lightmaps.h"
#include "tool/object_dump_analyzer.h"
#include "tool/reprocess_tag.h"
#include "tool/xsync.h"

#include <stdio.h>
#include <stdlib.h>

/* ---------- constants */

#define THIS_FILE "tool.cpp"

enum
{
	k_command_line_length = 256,
	k_maximum_command_arguments = 16,
	k_import_class_string_length = 512,
	k_progress_string_length = 512,
	k_maximum_import_files = 500
};

enum import_argument_type
{
	_import_argument_none = 0,
	_import_argument_relative_directory,
	_import_argument_source_directory,
	_import_argument_directory,
	_import_argument_tag_file,
	_import_argument_any_tag_file,
	_import_argument_data_file,
	_import_argument_font_file,
	_import_argument_unused8,
	_import_argument_string,
	_import_argument_enum,
	_import_argument_options
};

/* ---------- macros */

#define IMPORT_CLASS_VERB(import) (*(import)->verb == '~' ? (import)->verb + 1 : (import)->verb)

/* ---------- types */

typedef void (*import_class_proc)(char **arguments);

struct import_class_argument
{
	import_argument_type type;
	char const *name;
	void const *definition; // depends on the type: a subdirectory, a file filter, an enum or the options
	char const *description;
};

struct import_class
{
	char const *verb; // a leading '~' hides it from the users
	import_class_proc import;
	import_class_argument const *arguments;
	long argument_count;
	bool standalone; // does not need the game
};

struct import_definition_file_watch_context
{
	void *user_data;
};

struct import_file_index_builder
{
	file_reference *files;
	long file_count;
	long file_index;
};

/* ---------- prototypes */

void import_render_model(char **arguments);
void import_render_model_verbose(char **arguments);
void import_render_model_accurate(char **arguments);
void import_render_model_overwrite(char **arguments);
void extract_render_model_data(char **arguments);
void import_collision_model(char **arguments);
void import_physics_argv(char **arguments);
void import_physics_model(char **arguments);
void import_animations(char **arguments);
void import_animations_uncompressed(char **arguments);
void export_animations(char **arguments);
void target_animations(char **arguments);
void import_structure_from_jms(char **arguments);
void import_structure_verbose_from_jms(char **arguments);
void import_structure_compatible_from_jms(char **arguments);
void import_structure(char **arguments);
void import_structure_verbose(char **arguments);
void import_structure_old_portals(char **arguments);
void import_structure_overwrite(char **arguments);
void import_structure_compatible(char **arguments);
void analyze_structure_argv(char **arguments);
void import_sounds_one_shot(char **arguments);
void import_sounds_single_layer(char **arguments);
void import_sounds_single_mixed(char **arguments);
void import_sounds_multi_layer(char **arguments);
void import_sounds_looping(char **arguments);
void reimport_sound_tags(char **arguments);
void count_sounds(char **arguments);
void build_cache_file_for_scenario(char **arguments);
void synchronize_environment_objects(char **arguments);

static void print_version(char **arguments);

/* ---------- globals */

extern enum_definition sound_class_enum;

char command_line[k_command_line_length];
char *command_argv[k_maximum_command_arguments];

static struct
{
	bool currently_valid;
	bool persistent;
} tool_progress_globals;

static import_definition *global_import_definitions;
static short global_import_definition_count;

char const *k_import_render_model_explanation = "Directory containing the '\\render' directory you wish to import from";

static import_class_argument render_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "render", k_import_render_model_explanation }
};

static import_class render_import_class =
{
	"render",
	import_render_model,
	render_arguments,
	NUMBEROF(render_arguments),
	true
};

static import_class_argument render_verbose_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "render", k_import_render_model_explanation }
};

static import_class render_verbose_import_class =
{
	"render verbose",
	import_render_model_verbose,
	render_verbose_arguments,
	NUMBEROF(render_verbose_arguments),
	true
};

static import_class_argument render_accurate_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "render", k_import_render_model_explanation }
};

static import_class render_accurate_import_class =
{
	"render accurate",
	import_render_model_accurate,
	render_accurate_arguments,
	NUMBEROF(render_accurate_arguments),
	true
};

static import_class_argument render_overwrite_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "render", k_import_render_model_explanation }
};

static import_class render_overwrite_import_class =
{
	"render overwrite",
	import_render_model_overwrite,
	render_overwrite_arguments,
	NUMBEROF(render_overwrite_arguments),
	true
};

char const *k_extract_render_model_data_explanation = "Directory containing the *.render_model tag you wish to extract JMS files from";

static import_class_argument extract_render_data_arguments[] =
{
	{ _import_argument_tag_file, "render model", "render", k_extract_render_model_data_explanation }
};

static import_class extract_render_data_import_class =
{
	"extract render data",
	extract_render_model_data,
	extract_render_data_arguments,
	NUMBEROF(extract_render_data_arguments),
	true
};

char const *k_import_collision_model_and_physics_explanation = "Directory containing the '\\collision' directory you wish to import from";

static import_class_argument collision_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "collision", k_import_collision_model_and_physics_explanation }
};

static import_class collision_import_class =
{
	"collision",
	import_collision_model,
	collision_arguments,
	NUMBEROF(collision_arguments),
	false
};

static import_class_argument old_physics_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "collision", k_import_collision_model_and_physics_explanation }
};

static import_class old_physics_import_class =
{
	"old physics",
	import_physics_argv,
	old_physics_arguments,
	NUMBEROF(old_physics_arguments),
	false
};

char const *k_import_physics_model_explanation = "Directory containing the '\\physics' directory you wish to import from";

static import_class_argument physics_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "physics", k_import_physics_model_explanation }
};

static import_class physics_import_class =
{
	"physics",
	import_physics_model,
	physics_arguments,
	NUMBEROF(physics_arguments),
	false
};

char const *import_animations_explanation = "Directory containing the '\\animations' directory you wish to import from";

static import_class_argument animations_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "animations", import_animations_explanation }
};

static import_class animations_import_class =
{
	"animations",
	import_animations,
	animations_arguments,
	NUMBEROF(animations_arguments),
	false
};

char const *import_animations_uncompressed_explanation = "Directory containing the '\\animations' directory you wish to import from";

static import_class_argument animations_uncompressed_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "animations", import_animations_uncompressed_explanation }
};

static import_class animations_uncompressed_import_class =
{
	"animations uncompressed",
	import_animations_uncompressed,
	animations_uncompressed_arguments,
	NUMBEROF(animations_uncompressed_arguments),
	false
};

char const *export_animations_explanation = "Directory containing the '\\animations' directory you wish to export into";

static import_class_argument animations_export_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "animations", export_animations_explanation }
};

static import_class animations_export_import_class =
{
	"animations export",
	export_animations,
	animations_export_arguments,
	NUMBEROF(animations_export_arguments),
	false
};

char const *target_animations_explanation = "Directory containing the '\\animations' directory you wish to export into and the \\models directory that you want to target";

static import_class_argument animations_target_arguments[] =
{
	{ _import_argument_source_directory, "source directory", "animations", export_animations_explanation },
	{ _import_argument_source_directory, "target directory", "animations", target_animations_explanation }
};

static import_class animations_target_import_class =
{
	"animations target",
	target_animations,
	animations_target_arguments,
	NUMBEROF(animations_target_arguments),
	false
};

char const *import_structure_jms_explanation = "JMS file you wish to create a structure from";

char const *import_structure_jms_file_definition = "*.jms|*\\structure\\*.jms|Structure jms files must reside in a 'structure' sub-directory, for example, 'foo\\structure\\bar.jms'";

static import_class_argument structure_from_jms_arguments[] =
{
	{ _import_argument_data_file, "jms file", import_structure_jms_file_definition, import_structure_jms_explanation }
};

static import_class structure_from_jms_import_class =
{
	"structure from jms",
	import_structure_from_jms,
	structure_from_jms_arguments,
	NUMBEROF(structure_from_jms_arguments),
	true
};

static import_class_argument structure_verbose_from_jms_arguments[] =
{
	{ _import_argument_data_file, "jms file", import_structure_jms_file_definition, import_structure_jms_explanation }
};

static import_class structure_verbose_from_jms_import_class =
{
	"structure verbose from jms",
	import_structure_verbose_from_jms,
	structure_verbose_from_jms_arguments,
	NUMBEROF(structure_verbose_from_jms_arguments),
	true
};

static import_class_argument structure_compatible_from_jms_arguments[] =
{
	{ _import_argument_data_file, "jms file", import_structure_jms_file_definition, import_structure_jms_explanation }
};

static import_class structure_compatible_from_jms_import_class =
{
	"structure compatible from jms",
	import_structure_compatible_from_jms,
	structure_compatible_from_jms_arguments,
	NUMBEROF(structure_compatible_from_jms_arguments),
	true
};

static import_class_argument structure_arguments[] =
{
	{ _import_argument_relative_directory, "scenario directory", NULL, NULL },
	{ _import_argument_string, "bsp name", NULL, NULL }
};

static import_class structure_import_class =
{
	"~structure",
	import_structure,
	structure_arguments,
	NUMBEROF(structure_arguments),
	true
};

static import_class_argument structure_verbose_arguments[] =
{
	{ _import_argument_relative_directory, "scenario directory", NULL, NULL },
	{ _import_argument_string, "bsp name", NULL, NULL }
};

static import_class structure_verbose_import_class =
{
	"~structure verbose",
	import_structure_verbose,
	structure_verbose_arguments,
	NUMBEROF(structure_verbose_arguments),
	true
};

static import_class_argument structure_old_portals_arguments[] =
{
	{ _import_argument_relative_directory, "scenario directory", NULL, NULL },
	{ _import_argument_string, "bsp name", NULL, NULL }
};

static import_class structure_old_portals_import_class =
{
	"~structure old portals",
	import_structure_old_portals,
	structure_old_portals_arguments,
	NUMBEROF(structure_old_portals_arguments),
	true
};

static import_class_argument structure_overwrite_arguments[] =
{
	{ _import_argument_relative_directory, "scenario directory", NULL, NULL },
	{ _import_argument_string, "bsp name", NULL, NULL }
};

static import_class structure_overwrite_import_class =
{
	"~structure overwrite",
	import_structure_overwrite,
	structure_overwrite_arguments,
	NUMBEROF(structure_overwrite_arguments),
	true
};

static import_class_argument structure_compatible_arguments[] =
{
	{ _import_argument_relative_directory, "scenario directory", NULL, NULL },
	{ _import_argument_string, "bsp name", NULL, NULL }
};

static import_class structure_compatible_import_class =
{
	"~structure compatible",
	import_structure_compatible,
	structure_compatible_arguments,
	NUMBEROF(structure_compatible_arguments),
	true
};

static import_class_argument lightmaps_arguments[] =
{
	{ _import_argument_relative_directory, "scenario directory", NULL, NULL },
	{ _import_argument_string, "bsp name", NULL, NULL },
	{ _import_argument_string, "quality setting", NULL, NULL }
};

static import_class lightmaps_import_class =
{
	"lightmaps",
	generate_lightmaps,
	lightmaps_arguments,
	NUMBEROF(lightmaps_arguments),
	true
};

static import_class_argument structure_analyze_arguments[] =
{
	{ _import_argument_tag_file, "scenario_structure_bsp", "*.scenario_structure_bsp", NULL }
};

static import_class structure_analyze_import_class =
{
	"structure analyze",
	analyze_structure_argv,
	structure_analyze_arguments,
	NUMBEROF(structure_analyze_arguments),
	true
};

char const *import_bitmaps_explanation = "Directory containing the TIFF files you wish to import";

static import_class_argument bitmaps_arguments[] =
{
	{ _import_argument_source_directory, "source-directory", NULL, import_bitmaps_explanation }
};

static import_class bitmaps_import_class =
{
	"bitmaps",
	import_bitmaps,
	bitmaps_arguments,
	NUMBEROF(bitmaps_arguments),
	true
};

static import_class_argument bitmaps_with_type_arguments[] =
{
	{ _import_argument_source_directory, "source-directory", NULL, import_bitmaps_explanation },
	{ _import_argument_options, "type", "2dtextures|3dtextures|cubemaps|sprites|interface" }
};

static import_class bitmaps_with_type_import_class =
{
	"bitmaps with type",
	import_bitmaps_with_type,
	bitmaps_with_type_arguments,
	NUMBEROF(bitmaps_with_type_arguments),
	true
};

static import_class_argument bitmaps_debug_arguments[] =
{
	{ _import_argument_source_directory, "source directory", NULL, import_bitmaps_explanation }
};

static import_class bitmaps_debug_import_class =
{
	"bitmaps debug",
	import_bitmaps_debug,
	bitmaps_debug_arguments,
	NUMBEROF(bitmaps_debug_arguments),
	true
};

static import_class_argument monitor_bitmaps_arguments[] =
{
	{ _import_argument_none }
};

static import_class monitor_bitmaps_import_class =
{
	"~monitor bitmaps",
	monitor_changed_bitmaps,
	monitor_bitmaps_arguments,
	0,
	true
};

static import_class_argument tag_file_report_arguments[] =
{
	{ _import_argument_any_tag_file, "tag file", "*.*", NULL }
};

static import_class tag_file_report_import_class =
{
	"tag file report",
	tag_file_report,
	tag_file_report_arguments,
	NUMBEROF(tag_file_report_arguments),
	false
};

char const *import_text_explanation = "Directory containing the text files you wish to import";

static import_class_argument unicode_strings_arguments[] =
{
	{ _import_argument_source_directory, "source directory", NULL, import_text_explanation }
};

static import_class unicode_strings_import_class =
{
	"unicode strings",
	import_unicode_strings,
	unicode_strings_arguments,
	NUMBEROF(unicode_strings_arguments),
	true
};

static import_class_argument windows_font_arguments[] =
{
	{ _import_argument_font_file, "font file", NULL, NULL }
};

static import_class windows_font_import_class =
{
	"windows font",
	import_windows_font,
	windows_font_arguments,
	NUMBEROF(windows_font_arguments),
	false
};

static import_class_argument sounds_one_shot_arguments[] =
{
	{ _import_argument_source_directory, "source directory", NULL, "recursively imports sounds as one-offs" },
	{ _import_argument_enum, "type", &sound_class_enum, NULL }
};

static import_class sounds_one_shot_import_class =
{
	"sounds one shot",
	import_sounds_one_shot,
	sounds_one_shot_arguments,
	NUMBEROF(sounds_one_shot_arguments),
	true
};

static import_class_argument sounds_single_layer_arguments[] =
{
	{ _import_argument_source_directory, "source directory", NULL, "recursively imports sounds as single layer sounds" },
	{ _import_argument_enum, "type", &sound_class_enum, NULL }
};

static import_class sounds_single_layer_import_class =
{
	"sounds single layer",
	import_sounds_single_layer,
	sounds_single_layer_arguments,
	NUMBEROF(sounds_single_layer_arguments),
	true
};

static import_class_argument sounds_single_mixed_arguments[] =
{
	{ _import_argument_source_directory, "source directory", NULL, "imports sounds from directory as either one-shot or single layer, depending on if it's a file or directory" },
	{ _import_argument_enum, "type", &sound_class_enum, NULL }
};

static import_class sounds_single_mixed_import_class =
{
	"sounds single mixed",
	import_sounds_single_mixed,
	sounds_single_mixed_arguments,
	NUMBEROF(sounds_single_mixed_arguments),
	true
};

static import_class_argument sound_multi_layer_arguments[] =
{
	{ _import_argument_source_directory, "source directory", NULL, "imports sound from directory as multi-layer sound" },
	{ _import_argument_enum, "type", &sound_class_enum, NULL }
};

static import_class sound_multi_layer_import_class =
{
	"sound multi layer",
	import_sounds_multi_layer,
	sound_multi_layer_arguments,
	NUMBEROF(sound_multi_layer_arguments),
	true
};

static import_class_argument sound_looping_arguments[] =
{
	{ _import_argument_source_directory, "source directory", NULL, "imports sound from directory as looping sound" },
	{ _import_argument_enum, "type", &sound_class_enum, NULL }
};

static import_class sound_looping_import_class =
{
	"sound looping",
	import_sounds_looping,
	sound_looping_arguments,
	NUMBEROF(sound_looping_arguments),
	true
};

static import_class_argument reimport_sounds_arguments[] =
{
	{ _import_argument_relative_directory, "source directory", NULL, "reimports all sounds in this directory" }
};

static import_class reimport_sounds_import_class =
{
	"reimport sounds",
	reimport_sound_tags,
	reimport_sounds_arguments,
	NUMBEROF(reimport_sounds_arguments),
	true
};

static import_class_argument count_sound_tags_arguments[] =
{
	{ _import_argument_relative_directory, "root path", NULL, NULL }
};

static import_class count_sound_tags_import_class =
{
	"count sound tags",
	count_sounds,
	count_sound_tags_arguments,
	NUMBEROF(count_sound_tags_arguments),
	true
};

static import_class_argument count_class_sounds_arguments[] =
{
	{ _import_argument_enum, "sound class", &sound_class_enum, NULL }
};

static import_class count_class_sounds_import_class =
{
	"count class sounds",
	count_sounds,
	count_class_sounds_arguments,
	NUMBEROF(count_class_sounds_arguments),
	true
};

static import_class_argument camera_track_arguments[] =
{
	{ _import_argument_data_file, "source file", NULL, NULL }
};

static import_class camera_track_import_class =
{
	"camera track",
	import_camera_track,
	camera_track_arguments,
	NUMBEROF(camera_track_arguments),
	false
};

static import_class_argument create_vector_palette_arguments[] =
{
	{ _import_argument_none }
};

static import_class create_vector_palette_import_class =
{
	"create vector palette",
	generate_vector_palette,
	create_vector_palette_arguments,
	0,
	false
};

static import_class_argument vertex_shaders_arguments[] =
{
	{ _import_argument_options, "platform", "xbox|pc", NULL }
};

static import_class vertex_shaders_import_class =
{
	"vertex shaders",
	import_vertex_shaders,
	vertex_shaders_arguments,
	NUMBEROF(vertex_shaders_arguments),
	false
};

static import_class_argument import_damage_table_arguments[] =
{
	{ _import_argument_none }
};

static import_class import_damage_table_import_class =
{
	"import damage table",
	import_damage_table,
	import_damage_table_arguments,
	0,
	false
};

static import_class_argument xsync_arguments[] =
{
	{ _import_argument_none }
};

static import_class xsync_import_class =
{
	"xsync",
	xsync,
	xsync_arguments,
	0,
	true
};

static import_class_argument xsync_clean_arguments[] =
{
	{ _import_argument_none }
};

static import_class xsync_clean_import_class =
{
	"xsync clean",
	xsync_clean,
	xsync_clean_arguments,
	0,
	true
};

static import_class_argument xsync_robust_arguments[] =
{
	{ _import_argument_none }
};

static import_class xsync_robust_import_class =
{
	"xsync robust",
	xsync_robust,
	xsync_robust_arguments,
	0,
	true
};

static import_class_argument xsync_misc_arguments[] =
{
	{ _import_argument_none }
};

static import_class xsync_misc_import_class =
{
	"xsync misc",
	xsync_misc,
	xsync_misc_arguments,
	0,
	true
};

static import_class_argument build_cache_file_arguments[] =
{
	{ _import_argument_tag_file, "scenario", "*.scenario", NULL }
};

static import_class build_cache_file_import_class =
{
	"build cache file",
	build_cache_file_for_scenario,
	build_cache_file_arguments,
	NUMBEROF(build_cache_file_arguments),
	false
};

static import_class_argument version_arguments[] =
{
	{ _import_argument_none }
};

static import_class version_import_class =
{
	"version",
	print_version,
	version_arguments,
	0,
	true
};

static import_class_argument fix_tags_arguments[] =
{
	{ _import_argument_options, "action", "blank-model|old-model-shader", NULL }
};

static import_class fix_tags_import_class =
{
	"fix tags",
	fix_tags,
	fix_tags_arguments,
	NUMBEROF(fix_tags_arguments),
	false
};

static import_class_argument dump_tag_table_arguments[] =
{
	{ _import_argument_options, "tag type", "shader_environment|shader_stencilshadow", NULL }
};

static import_class dump_tag_table_import_class =
{
	"dump tag table",
	dump_tag_table,
	dump_tag_table_arguments,
	NUMBEROF(dump_tag_table_arguments),
	false
};

static import_class_argument object_dump_analyze_arguments[] =
{
	{ _import_argument_directory, "directory", NULL, NULL }
};

static import_class object_dump_analyze_import_class =
{
	"object dump analyze",
	object_dump_analyze,
	object_dump_analyze_arguments,
	NUMBEROF(object_dump_analyze_arguments),
	false
};

static import_class_argument reprocess_tag_files_arguments[] =
{
	{ _import_argument_directory, "directory", NULL, NULL }
};

static import_class reprocess_tag_files_import_class =
{
	"reprocess tag files",
	reprocess_tag_files,
	reprocess_tag_files_arguments,
	NUMBEROF(reprocess_tag_files_arguments),
	false
};

static import_class_argument strip_tag_files_arguments[] =
{
	{ _import_argument_none }
};

static import_class strip_tag_files_import_class =
{
	"strip tag files",
	strip_tag_files,
	strip_tag_files_arguments,
	0,
	false
};

static import_class_argument verify_tag_files_arguments[] =
{
	{ _import_argument_none }
};

static import_class verify_tag_files_import_class =
{
	"verify tag files",
	verify_tag_files,
	verify_tag_files_arguments,
	0,
	false
};

static import_class_argument strip_single_tag_file_arguments[] =
{
	{ _import_argument_string, "tag", NULL, NULL }
};

static import_class strip_single_tag_file_import_class =
{
	"~strip single tag file",
	strip_single_tag_file,
	strip_single_tag_file_arguments,
	NUMBEROF(strip_single_tag_file_arguments),
	false
};

static import_class_argument synchronize_environment_objects_arguments[] =
{
	{ _import_argument_tag_file, "scenario", "*.scenario", NULL },
	{ _import_argument_tag_file, "scenario_structure_bsp", "*.scenario_structure_bsp", NULL }
};

static import_class synchronize_environment_objects_import_class =
{
	"synchronize environment objects",
	synchronize_environment_objects,
	synchronize_environment_objects_arguments,
	NUMBEROF(synchronize_environment_objects_arguments),
	false
};

static import_class const *import_classes[] =
{
	&render_import_class,
	&render_verbose_import_class,
	&render_accurate_import_class,
	&render_overwrite_import_class,
	&extract_render_data_import_class,
	&collision_import_class,
	&old_physics_import_class,
	&physics_import_class,
	&animations_import_class,
	&animations_uncompressed_import_class,
	&animations_export_import_class,
	&animations_target_import_class,
	&structure_from_jms_import_class,
	&structure_verbose_from_jms_import_class,
	&structure_compatible_from_jms_import_class,
	&structure_import_class,
	&structure_verbose_import_class,
	&structure_old_portals_import_class,
	&structure_overwrite_import_class,
	&structure_compatible_import_class,
	&lightmaps_import_class,
	&bitmaps_import_class,
	&bitmaps_with_type_import_class,
	&bitmaps_debug_import_class,
	&monitor_bitmaps_import_class,
	&unicode_strings_import_class,
	&windows_font_import_class,
	&sounds_one_shot_import_class,
	&sounds_single_layer_import_class,
	&sounds_single_mixed_import_class,
	&sound_multi_layer_import_class,
	&sound_looping_import_class,
	&reimport_sounds_import_class,
	&count_sound_tags_import_class,
	&count_class_sounds_import_class,
	&camera_track_import_class,
	&vertex_shaders_import_class,
	&xsync_import_class,
	&xsync_clean_import_class,
	&xsync_robust_import_class,
	&xsync_misc_import_class,
	&build_cache_file_import_class,
	&version_import_class,
	&fix_tags_import_class,
	&dump_tag_table_import_class,
	&object_dump_analyze_import_class,
	&reprocess_tag_files_import_class,
	&strip_tag_files_import_class,
	&strip_single_tag_file_import_class,
	&verify_tag_files_import_class,
	&structure_analyze_import_class,
	&import_damage_table_import_class,
	&synchronize_environment_objects_import_class,
	&tag_file_report_import_class
};

/* ---------- code */

bool tool_can_save_tag(long tag_index, bool silent)
{
	bool result = false;

	if (tag_index != NONE)
	{
		if (!tag_read_only(tag_index))
		{
			result = true;
		}
		else if (!silent)
		{
			tag_group *group = tag_group_get(tag_get_group_tag(tag_index));

			error(_error_silent, "the %s tag '%s' must be checked out from source safe before it can be modified.", group->name, tag_get_name(tag_index));
		}
	}

	return result;
}

void tool_tag_block_resize_internal(tag_block *block, long element_count, char const *element_count_string, char const *file, long line)
{
	match_assert(THIS_FILE, 194, block);
	match_assert(THIS_FILE, 195, block->definition);
	match_assert(THIS_FILE, 196, element_count >= 0);

	if (element_count > block->definition->maximum_element_count)
	{
		error(_error_immediate, "### FATAL ERROR tool overflowed %s (%s==%d > %s==%d at %s #%d)", block->definition->name, element_count_string, element_count, block->definition->maximum_element_count_string, block->definition->maximum_element_count, file, line);
	}
	else if (!tag_block_resize(block, element_count))
	{
		error(_error_immediate, "### FATAL ERROR tool can't resize %s, out of memory? (%s==%d at %s #%d)", block->definition->name, element_count_string, element_count, file, line);
	}
}

long tool_tag_block_add_element_internal(tag_block *block, char const *file, long line)
{
	long new_element_index = NONE;

	match_assert(THIS_FILE, 225, block);
	match_assert(THIS_FILE, 226, block->definition);

	if (block->count + 1 > block->definition->maximum_element_count)
	{
		error(_error_immediate, "### FATAL ERROR tool overflowed %s (%s==%d at %s #%d)", block->definition->name, block->definition->maximum_element_count_string, block->definition->maximum_element_count, file, line);
	}
	else
	{
		new_element_index = tag_block_add_element(block);
		if (new_element_index == NONE)
		{
			error(_error_immediate, "### FATAL ERROR tool can't add element to %s, out of memory? (%s #%d)", block->definition->name, file, line);
		}
	}

	match_assert(THIS_FILE, 245, new_element_index != NONE);

	return new_element_index;
}

void tool_duplicate_recursive_tag_block_elements_internal(tag_block const *source_block, tag_block *destination_block, char const *file, long line)
{
	match_assert(THIS_FILE, 257, source_block);
	match_assert(THIS_FILE, 258, destination_block);
	match_assert(THIS_FILE, 259, source_block->definition);
	match_assert(THIS_FILE, 260, source_block->definition == destination_block->definition);

	if (!duplicate_recursive_tag_block_elements(source_block, destination_block))
	{
		error(_error_immediate, "### FATAL ERROR tool can't duplicate %s, out of memory? (%s #%d)", source_block->definition->name, file, line);
	}
}

void tool_tag_data_resize_internal(tag_data *data, unsigned long size, char const *size_string, char const *file, long line)
{
	match_assert(THIS_FILE, 282, data);
	match_assert(THIS_FILE, 283, data->definition);

	if (size > data->definition->maximum_size)
	{
		error(_error_immediate, "### FATAL ERROR tool overflowed %s (%s==%d > %s==%d at %s #%d)", data->definition->name, size_string, size, data->definition->maximum_size_string, data->definition->maximum_size, file, line);
	}
	else if (!tag_data_resize(data, size))
	{
		error(_error_immediate, "### FATAL ERROR tool can't resize %s, out of memory? (%s==%d at %s #%d)", data->definition->name, size_string, size, file, line);
	}
}

bool tool_build_paths(char const *source_name, char const *data_directory_name, file_reference *directory, char *tag_directory_name, char *tag_name)
{
	if (directory)
	{
		char path[k_maximum_filename_length];

		sprintf(path, "%s%s", "data\\", source_name);
		if (data_directory_name)
		{
			sprintf(path + strlen(path), "%s%s", "\\", data_directory_name);
		}

		while (strchr(path, '/'))
		{
			*strchr(path, '/') = '\\';
		}
		csstrlwr(path);

		file_reference_create_from_path(directory, path, true);
	}

	strcpy(tag_directory_name, source_name);
	while (strchr(tag_directory_name, '/'))
	{
		*strchr(tag_directory_name, '/') = '\\';
	}
	csstrlwr(tag_directory_name);

	if (tag_name)
	{
		sprintf(tag_name, "%s%s%s", tag_directory_name, "\\", strrchr(tag_directory_name, '\\') ? strrchr(tag_directory_name, '\\') + 1 : tag_directory_name);
	}

	return directory ? file_exists(directory) : true;
}

static import_class const *get_import_class_by_verb(char *verb)
{
	import_class const *result = NULL;
	char buffer[k_import_class_string_length];
	char *character;
	short class_index;

	strcpy(buffer, verb);
	csstrlwr(buffer);
	for (character = strchr(buffer, '-'); character; character = strchr(character + 1, '-'))
	{
		*character = ' ';
	}

	for (class_index = 0; class_index < NUMBEROF(import_classes); class_index++)
	{
		char const *class_verb = IMPORT_CLASS_VERB(import_classes[class_index]);

		if (class_verb && !strcmp(class_verb, buffer))
		{
			result = import_classes[class_index];
			break;
		}
	}

	return result;
}

static void print_import_class_usage(import_class const *import)
{
	char const *verb = IMPORT_CLASS_VERB(import);

	if (verb)
	{
		char buffer[k_import_class_string_length];
		char *character;
		long argument_index;

		strcpy(buffer, verb);
		for (character = strchr(buffer, ' '); character; character = strchr(character + 1, ' '))
		{
			*character = '-';
		}
		printf("  %s", buffer);

		for (argument_index = 0; argument_index < import->argument_count; argument_index++)
		{
			strcpy(buffer, import->arguments[argument_index].name);
			for (character = strchr(buffer, ' '); character; character = strchr(character + 1, ' '))
			{
				*character = '-';
			}
			printf(" <%s>", buffer);
		}

		printf("\n");
	}
}

static import_definition *get_import_definition(short index)
{
	match_assert(THIS_FILE, 438, index>=0 && index<global_import_definition_count);

	return &global_import_definitions[index];
}

static import_definition *get_import_definition_from_file_reference(file_reference const *file)
{
	import_definition *result = NULL;
	char name[k_maximum_filename_length];
	short index;

	file_reference_get_name(file, FLAG(_name_extension_bit), name);
	csstrlwr(name);

	for (index = 0; index < global_import_definition_count; index++)
	{
		import_definition *definition = get_import_definition(index);

		if (!strlen(definition->name) || !strcmp(definition->name, name))
		{
			result = definition;
			break;
		}
	}

	return result;
}

import_definition *get_import_definition_from_file_reference(import_definition *definitions, short definition_count, file_reference const *file)
{
	global_import_definitions = definitions;
	global_import_definition_count = definition_count;

	return get_import_definition_from_file_reference(file);
}

static bool qsort_import_file_references(void const *element0, void const *element1, void const *user_data)
{
	file_reference const *file0 = (file_reference const *)element0;
	file_reference const *file1 = (file_reference const *)element1;
	import_definition *definition0 = get_import_definition_from_file_reference(file0);
	import_definition *definition1 = get_import_definition_from_file_reference(file1);

	if (!definition1)
	{
		return false;
	}
	else if (!definition0)
	{
		return true;
	}
	else if (definition0 != definition1)
	{
		return definition0 > definition1;
	}
	else
	{
		char name0[k_maximum_filename_length];
		char name1[k_maximum_filename_length];

		file_reference_get_name(file0, FLAG(_name_filename_bit), name0);
		file_reference_get_name(file1, FLAG(_name_filename_bit), name1);

		return strcmp(name0, name1) > 0;
	}
}

bool use_import_definitions(import_definition *definitions, short definition_count, file_reference const *directory, void *user_data)
{
	bool success = true;
	file_reference *files = (file_reference *)match_malloc(THIS_FILE, 520, k_maximum_import_files * sizeof(file_reference));

	global_import_definitions = definitions;
	global_import_definition_count = definition_count;

	if (files)
	{
		short file_count = (short)find_files(0, directory, k_maximum_import_files, files);
		short index;

		qsort_elements(files, file_count, sizeof(file_reference), qsort_import_file_references, NULL);

		for (index = 0; index < file_count; index++)
		{
			file_reference *file = &files[index];
			import_definition *definition = get_import_definition_from_file_reference(file);

			if (definition)
			{
				char name[k_maximum_filename_length];

				file_reference_get_name(file, FLAG(_name_filename_bit) | FLAG(_name_extension_bit), name);
				printf("### %s\n", name);

				if (!definition->import_file(file, user_data))
				{
					success = false;
					break;
				}
			}
		}

		for (index = 0; index < global_import_definition_count; index++)
		{
			import_definition *definition = get_import_definition(index);

			if (definition->import_done)
			{
				definition->import_done(user_data);
			}
		}

		match_free(THIS_FILE, 567, files);
	}
	else
	{
		error(_error_silent, "couldn't allocate memory for directory scan.");
	}

	return success;
}

static bool import_file_index_builder_next(void *user_data, file_reference *file, file_last_modification_date *date)
{
	import_file_index_builder *builder = (import_file_index_builder *)user_data;
	bool result = false;

	if (builder->file_index < builder->file_count)
	{
		file_reference_copy(file, &builder->files[builder->file_index]);
		file_get_last_modification_date(&builder->files[builder->file_index], date);
		builder->file_index++;
		result = true;
	}

	return result;
}

static void import_file_changed(import_definition_file_watch_context *context, file_change_type change_type, file_reference const *file)
{
	import_definition *definition = get_import_definition_from_file_reference(file);

	if (definition)
	{
		file_reference changed_file;

		file_reference_copy(&changed_file, file);
		if (definition->import_file(&changed_file, context->user_data))
		{
			file_reference tag_file;

			if (definition->get_tag_file && definition->get_tag_file(&changed_file, &tag_file))
			{
				import_file_index_builder import_builder;
				s_tag_file_index_builder builder;

				import_builder.files = &tag_file;
				import_builder.file_count = 1;
				import_builder.file_index = 0;
				builder.user_data = &import_builder;
				builder.next_proc = import_file_index_builder_next;
				builder.update_existing_files = true;
				tag_files_xbox_synchronize_xbox_with_pc_custom(0, &builder);
			}
			else
			{
				tag_files_xbox_synchronize_xbox_with_pc(0);
			}

			printf("\nPress any key that's enter to quit...\n");
		}
	}
}

void data_change_watch_with_import_definitions(import_definition *definitions, short definition_count, file_reference const *directory, void *user_data)
{
	unsigned long watch;

	file_change_watch_initialize();

	watch = file_change_watch_create(directory);
	if (watch != NONE)
	{
		import_definition_file_watch_context context;
		bool done;
		short index;

		context.user_data = user_data;
		done = false;
		global_import_definitions = definitions;
		global_import_definition_count = definition_count;

		printf("starting data file change watch...\n");
		printf("Press any key that's enter to quit...\n");

		while (!done)
		{
			file_change_watch_do_work(watch, (file_change_callback)import_file_changed, &context, true, &done);
		}

		for (index = 0; index < global_import_definition_count; index++)
		{
			import_definition *definition = get_import_definition(index);

			if (definition->import_done)
			{
				definition->import_done(user_data);
			}
		}

		file_change_watch_delete(watch);
	}

	file_change_watch_dispose();
}

static short get_command_line(char ***arguments)
{
	short argument_count = 0;
	char const *blanks = " \n";
	char const *quotes = "\"\n";
	char const *separators = blanks;
	char *argument;

	fgets(command_line, k_command_line_length + 1, stdin);
	command_line[k_command_line_length] = '\0';

	if (strncmp(command_line, "tool ", 5))
	{
		csmemmove(&command_line[5], command_line, k_command_line_length - 5);
		strcpy(command_line, "tool");
		command_line[4] = ' ';
	}

	*arguments = command_argv;
	argument = strtok(command_line, separators);
	while (argument && argument_count < k_maximum_command_arguments)
	{

		if (separators == quotes)
		{
			separators = blanks;
		}
		else if (!strncmp(argument, quotes, 1))
		{
			separators = quotes;
		}

		(*arguments)[argument_count++] = argument;
		argument += strlen(argument) + 1;
		argument = strtok(argument, separators);
	}

	return argument_count;
}

void tool_progress_dispose(void)
{
	tool_progress_globals.currently_valid = false;
	progress_set_default_callbacks(NULL);
}

void tool_progress_set_persistent(bool persistent)
{
	tool_progress_globals.persistent = persistent;
}

static void tool_progress_new(char const *description, void *user_data)
{
	char buffer[k_progress_string_length];

	_snprintf(buffer, sizeof(buffer), "%s...", description);
	buffer[sizeof(buffer) - 1] = '\0';
	printf("%-79s\r", buffer);
	tool_progress_globals.currently_valid = true;
}

static void tool_progress_update(char const *description, char const *optional_description, long progress, void *user_data)
{
	char buffer[k_progress_string_length];

	_snprintf(buffer, sizeof(buffer), "%s... %2d%%", description, progress);
	buffer[sizeof(buffer) - 1] = '\0';
	printf("%-79s\r", buffer);
}

static void tool_progress_done(char const *description, void *user_data)
{
	match_assert(THIS_FILE, 809, tool_progress_globals.currently_valid);

	if (tool_progress_globals.persistent)
	{
		char buffer[k_progress_string_length];

		_snprintf(buffer, sizeof(buffer), "%s... done", description);
		buffer[sizeof(buffer) - 1] = '\0';
		printf("%-79s\n", buffer);
	}
	else
	{
		printf("%-79s\r", "");
	}

	tool_progress_globals.currently_valid = false;
}

static void print_version(char **arguments)
{
	main_print_version();
}

void tool_progress_initialize(void)
{
	progress_callbacks callbacks;

	csmemset(&callbacks, 0, sizeof(callbacks));
	callbacks.new_proc = tool_progress_new;
	callbacks.update_proc = tool_progress_update;
	callbacks.done_proc = tool_progress_done;
	progress_set_default_callbacks(&callbacks);

	tool_progress_globals.currently_valid = false;
	tool_progress_globals.persistent = false;
}

int main(int argc, char **argv)
{
	setbuf(stdout, NULL);
	setbuf(stderr, NULL);

	__try
	{
		if (shell_initialize())
		{
			short remaining_commands = 1;

			while (remaining_commands-- > 0)
			{
				import_class const *import;

				if (argc >= 2 && (import = get_import_class_by_verb(argv[1])) != NULL)
				{
					if (argc == import->argument_count + 2)
					{
						console_initialize();
						terminal_output_to_console(true);
						tool_progress_initialize();
						error_geometry_initialize();
						if (!import->standalone)
						{
							game_initialize();
						}

						import->import(argv + 2);
						remaining_commands = 0;

						if (!import->standalone)
						{
							game_dispose();
						}
						tool_progress_dispose();
						error_geometry_dispose();
						console_dispose();
					}
					else
					{
						printf("usage: %s verb <options..>\n", argv[0]);
						print_import_class_usage(import);
					}
				}
				else
				{
					short class_index;

					printf("usage: %s verb <options..>\n", argv[0]);
					for (class_index = 0; class_index < NUMBEROF(import_classes); class_index++)
					{
						print_import_class_usage(import_classes[class_index]);
					}
				}

				if (remaining_commands > 1)
				{
					printf("\ntool>");
					argc = get_command_line(&argv);
				}
			}

			if (is_debugger_present())
			{
				char buffer[256];

				printf("\npress any key labeled enter ");
				gets(buffer);
			}

			shell_dispose();
		}
	}
	__except (generic_exception_filter(GetExceptionCode(), GetExceptionInformation()))
	{
		printf("fatal error encountered, aborting\n");
	}

	return 0;
}
