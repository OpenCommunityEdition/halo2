# What still differs in the Windows programs of September 27 2004

State of December 26 2026, from a complete build: 122 different functions, 50,103 bytes. Where nothing else is said the function is written, does the
same as the original, and differs in registers, stack slots or the order of instructions. [windows_programs_2004.md](windows_programs_2004.md#state)
tells what decides that.

| Function | File | Programs | Bytes | What differs |
|---|---|---|---|---|
| `process_trace` | `tool/import_bitmaps_processor.cpp` | tool | 15,472 | about 1,000 of 4,882 instructions, registers and order in about five places. In the original it stands behind `build_procedural_map`; moved there, `process_convolution` differs again |
| `_$E21` | `cseries/profile.cpp` | blam, tool, sapien | 2,690 | the source is right (the table of attributions); equal for about 1 of 64 numbers of declarations before it |
| `build_pixel_shader_combiners` | `shaders/shader_postprocess_definitions.cpp` | blam | 5,896 | the old builder: 17 of 1,851, registers |
| `actor_move_calculate_directional_flying_movement` | `ai/actor_moving_vehicle_directional_flying.cpp` | blam, tool, sapien, guerilla | 1,416 | only the stack slot of `last_throttle`; about 1,000 forms |
| `hud_messaging_render` | `interface/hud_messaging.cpp` | blam, sapien | 2,026 | 3 of 655: the scheduler puts `pop ecx` behind the last `movsd` |
| `build_geometry_buckets` | `tool/lightmaps/lightmap_proxy.cpp` | tool | 3,718 | 1 of 1,230: base and index of an address exchanged |
| `compute_light_probe` | `tool/lightmaps/lightmaps.cpp` | tool | 3,450 | 134 of 1,032, only stack slots |
| `source_depot_build_changelist_text` | `source_control/source_control_source_depot.cpp` | blam, sapien, guerilla | 876 | 3 instructions, registers |
| `extract_bitmap` | `bitmaps/bitmap_extract.cpp` | blam, tool | 1,210 | 4 of 398, a store too early |
| `update_potentially_audible_looping_sound` | `sound/game_sound.cpp` | blam, sapien | 1,097 | two stack slots with equal weight |
| `cull_unused_animations` | `animations/animation_definitions.cpp` | blam, tool | 895 | 3 of 319: one use of `final_count` that leaves no code is missing |
| `merge_radiance_bitmaps` | `tool/lightmaps/lightmaps_util.cpp` | tool | 1,548 | 3 of 528: base and index exchanged |
| `extract_mipmap_chain` | `bitmaps/bitmap_extract.cpp` | blam, tool | 758 | 29 of 278, a shared sum |
| `compute_indirect_illumination_entries` | `tool/lightmaps/lightmap_intermediate_geometry.cpp` | tool | 1,291 | 13 of 446: the order of three stores, two slots, one x87 order |
| `bitmap_2d_alpha_bleed` | `bitmaps/bitmap_utilities.cpp` | blam, tool | 628 | two reloads exchanged |
| `compute_lpc_weights` | `tool/extract_lpc_data.cpp` | tool | 899 | the type that holds the running sum is not known |
| `get_cell_click_character` | `guerilla/edit_grid_field_renderer.cpp` | guerilla | 614 | 6 of 235, two loads exchanged |
| `geometry_section_add_resource` | `geometry/geometry_block.cpp` | blam, tool, sapien, guerilla | 148 | 6 of 56: the constant 2 stays in a register in the original |
| `build_noise` | `tool/import_bitmaps_processor.cpp` | tool | 474 | 13 of 172, esi and edi exchanged |
| `compute_autocorrelation` | `tool/extract_lpc_data.cpp` | tool | 372 | about 3 instructions |
| `extended_real_to_long` | `sound/sound_import/sound_aiff.cpp` | tool | 212 | two jump targets |

The other 101 (4,413 bytes) are small: inline functions and templates of ATL, the C++ library and our own headers that a file has in the original and not in
ours, mostly because the function that used them was dropped by the linker, and in blam functions of 1 to 9 bytes that nobody calls and whose names are
not known. `python tools/match.py -v tool04 <file>` lists those of a file.

## Notes per file

What was tried in vain, for the files that still have an open function. "Registers" and "slots" mean that the code does the same, and only the compiler's
choice of registers or places on the stack is another. Some of it is older than the table above.

- `ai/actor_moving_vehicle_directional_flying.cpp`: actor_move_calculate_directional_flying_movement: last_throttle shares the slot of avoidance_throttle in ours, of movement_vector in the original; it does so when avoidance_throttle is used once more after it. 500 arrangements of the scopes of all locals and 285 combinations of 23 named or left out intermediates change nothing
- `ai/sector_*.cpp`: names of the debug switches (g_optimize_*, g_ignore_two_sided_*, g_flood_fill_untouched_surfaces, g_debug_intersection_sector*_index) are guesses
- `animations/animation_definitions.cpp`: remove_animation_data: default_data is in edi (ours: animated_node_flags); cull_unused_animations: the last assertion reads the count again; convert_old_uncompressed_data: one swapped pair
- `bitmaps/bitmap_extract.cpp`: preprocess_plate, extract_get_bitmap_format, extract_mipmap_chain, extract_bitmap_to_group: registers and stack slots, the code is the same
- `bitmaps/bitmap_utilities.cpp`: bitmap_2d_sharpen (order of the subtractions), bitmap_2d_alpha_bleed (2 swapped loads, a constant), bitmap_expand (fidiv for fild, fdivp; casts tried), bitmap_2d_shrink (11 instructions, order)
- `geometry/geometry_block.cpp`: geometry_block_link (30 of 343: which of block_info and owner_structure keeps ebx/edi; 20 variants of the offsets), geometry_section_add_resource (6 of 56: the 2 of MAX(alignment_bits, 2) comes from a register; about 80 forms of the maximum, the sum and their order tried; the number of declarations and a precompiled header change nothing), geometry_section_stream_to_block (same instructions, stack slots of the second loop). geometry_section_add_resource: `resource_offset += sizeof(...)` gives the order of the sum (4 of 56). The 2 goes into a register when the function has a third use of it that vanishes late; two branches with the same MAX do that, but leave their comparison. Constants through references, structures, classes, loops and inline functions do not
- `cache/cache_file_builder.cpp`: build_cache_file_vprintf: the original has the buffer as c_static_string<1024> with clear() and a member that prints a va_list (blam 0x7d8ee0, 0x7d8ef0: cvsnzprintf(m_string, 1024, format, arguments), no assertion, void). Written so both are equal, but the new member in memory/static_arrays.h moves the number of declarations and about 25 functions of every program lose registers
- `editor/string_editor_base.cpp`: every function equal; empty() asks array_template::empty() in the original (blam 0x9335b0, `return size() == 0;`); as a new member in memory/array.h it costs 7 other functions their registers, so it is still written out
- `guerilla/edit_grid_field_renderer.cpp`: get_cell_click_character: the original loads point.x before text_rect.top and subtracts the left edge from it before it adds the top. 60 spellings of the comparison, locals and the number of declarations change nothing. 700 random forms of the comparison (order, grouping, named width, height and offset, inline helpers): with `point.x - left - top > Width() - bottom` the loads stand in the original's order, but then top is subtracted on the left instead of added on the right (2 instructions)
- `guerilla/error_dialog.cpp`: CDC::Rectangle and three calls through member pointers (guerilla 0x4015f0-0x401610, 0x401710) are not of this file: a file linked between block_indent and error_dialog, whose own functions the linker dropped, was the first to have them
- `guerilla/function_grid_field_editor.cpp`: start_editing is equal with a class derived from CColorDialog that has 4 more bytes and no vtable (AFX_NOVTABLE). Only the 4 bytes and the missing vtable are in the original; the name and the member are inferred
- `guerilla/guerilla_application.cpp`: extract_text_from_data_object is equal with a disabled helper that lists the formats of the data object, as in May 2003 (see [project.md](project.md#the-prototype-of-may-2003)): reconstructed
- `memory/sliding_window.cpp`: newest_sequence_number and trailing_edge are right: their last 5 bytes (blam04_sub_0073ff90, blam04_sub_00740070 and the same in tool, sapien, guerilla) are entries of their own in map.txt and should be joined to them. The rest under it is not Bungie code but libraries that docs/project.md leaves out: tool 0x55eff0-0x568550 is Havok (convexhull, hkGeomConvexHullBuilder.cpp), 0x55c500-0x55efc0 a speech library (its helpers at 0x54c3b0 are already library:-). Should be library:- in the map
- `physics/physics_model_definitions.cpp`: every function equal but hkListShape::getChildShape(int) (tool 0x7be760), which is inline in the SDK (`return m_childInfo[i].m_shape;`): with that body in physics/havok_tag_shapes.h it is equal, but physics_model_postprocess_phantoms changes its registers in all four programs, at any number of declarations; 16 orders of its statements tried
- `sapien/custom_field_dialogs.cpp`: every function equal; subtract_vectors3d (0x418440) stands in the object, but nothing that is left in it calls it
- `sapien/structure_paint_game_view_message_handler.cpp`: every function equal; the vector constructor iterator (0x4867b0) stands in front of the first function, so something there had an array of objects with a constructor: not found
- `shaders/shader_postprocess_definitions.cpp`: read_pixel_shader_code_line: the block `return _pixel_shader_code_line_end` stands before the found line type. Only in blam, old builder: build_pixel_shader_combiners (17 instructions: esi and edi swapped in the switch case, one lea), build_default_render_states (registers). blam04 0x428010, 0x428070, 0x428080: methods that do nothing or return NONE, nothing calls them, not written
- `simulation/game_interface/*`: functions of 3-9 bytes (constants, constructors) are folded in the exe: which placeholder is which is only known from the vtables
- `sound/game_sound.cpp`: update_potentially_audible_looping_sound: two stack slots (audible_last_frame, controller_identifier) the other way round; order of declarations ruled out; by the rule for stack slots (matching.md) the original counts one more reference to `loop_identifier` or has one more small spilled local; forms of the ternaries, of the inline functions and of the declarations tried
- `tool/export_tag_to_XML.cpp`: every function equal; _random_range (0x402d00) stands behind the last function, in front of extract_lpc_data: of this file or of a dropped one after it, no caller is left there
- `tool/extract_lpc_data.cpp`: complete. compute_autocorrelation and compute_lpc_weights used iterators and functors of boost (counting_iterator, probably lambda) that are not in our headers; written as loops and own functors
- `tool/fix_tag_group.cpp`: the vector constructor iterator (0x405a00) stands in front of fix_tag_convert_old_version; no function that is left in the object uses it (many fix_ functions were dropped by the linker)
- `tool/geometry/connected_geometry/process/connected_geometry_edge_builder.cpp`: rectangle3d_center, append and grow_fill of array_template<long>, bit_vector_resize of array_template<unsigned long>: nothing in the file that we know uses them. The original had about 570 more lines before build (its first assertion moved from line 64 to 638 since May 2003), probably functions that the linker dropped
- `tool/lightmaps/lightmap_intermediate_geometry.cpp`: compute_indirect_illumination_entries: the original does not know that the entry is still 0 when there are no managers (it goes to the assertion, ours past it), and `this` and the step have each other's slot; places and forms of the zeros, scopes of the entry, a helper for the sum tried
- `tool/lightmaps/lightmap_proxy.cpp`: build_geometry_buckets: one address in the first inlined find_geometry_bucket, `[index + base]` for `[base + index]`; `begin()`, pointers, references, the type of the member or parameter, a function that is not a member, the scope of the index, declarations and statements in front do not change it
- `tool/lightmaps/lightmaps.cpp`: compute_light_probe: the instructions are right, only stack slots differ. Their order depends on how many locals are in memory (one more or less turns it), not on names, order or loops; the file name in a block of its own puts the first four right, but joins it with the ray; by the rule for stack slots (matching.md) our source gives the places that ours has. The order of the original follows, for one, from a `filename` of 20 bytes, a local of 52 in a block of its own and one of 8, but nothing in the code shows the last two
- `tool/lightmaps/lightmaps_util.cpp`: complete but for `half_to_real` (0x4daa40, a copy of the inline function in bitmaps.cpp; nothing in the object calls it, so its user was dropped by the linker) and merge_radiance_bitmaps (two addresses in the loop over incident lights, `[base + index]` for `[index + base]`; pointers, order, casts, declarations, the form of `add`, of the count and of the loop tried: none turns them)

## Equal, but not yet as in the original

- `sapien/property_field_color_handler.cpp`: OnChange, OnInitDialog and reset_address are equal only with an invented assertion in the constructor of c_update_lock. The original's constructor (0x40f900) has none and is that of `c_updating_lock` in `utility_wrappers.h`. With that class ours is inlined, where the original calls it. The assertion has to go; to be tried again with the common precompiled header, which changes what is inlined
- `source_control/source_control_source_depot.cpp`: source_depot_build_changelist_text: `g_sdapi` for SetArg goes straight into esi in the original, through eax in ours. 230 structures of the loop (named flags, path and result, `continue`, order of the two objects) and 25 forms of the call change nothing
- `tag_files/tag_files.cpp`: tag_file_get_file_reference is equal in all four since the result of strchr has a name and the length is computed in a step of its own before it is tested. Worth trying where only registers differ: a block that stands between the computation of a value and its test lowers its priority for a register
- `tool/lightmaps/lightmap_datum.cpp`: add_scenery_object_to_world_proxy: the loops over the regions stand in an `if` with the condition of the loop, `if (index < count) for (; index < count; ...)`: a stand-in for something that is not found yet. To be tried again with the common precompiled header
- `tool/lightmaps/texture_atlas.cpp`: rasterize: `this` stays in ebx, ours has the flag there or reads it first; rasterize_subcharts: neighbor_y and the bit vector change registers (nesting and order of the tests tried); reduce: registers, and the original computes the address of a copied neighbor once
- `tool/lightmaps/lightmaps_util.cpp`: complete but for `half_to_real` (0x4daa40, a copy of the inline function in bitmaps.cpp; nothing in the object calls it, so its user was dropped by the linker) and merge_radiance_bitmaps (two addresses in the loop over incident lights, `[base + index]` for `[index + base]`; pointers, order and casts tried)

blam.exe is linked without folding and without dropping: each inline function and template instance stands in it once, in the first object that has it. So what
our objects have and its map has nowhere is a helper that the original does not have (about 150 names, 11 KB: array_template::get_element and element of many
types, simulation_definition_index_*, `static __forceinline` parts of functions), and a function without a name can be told from its neighbours in our object.

## Tables of the Windows programs that the source does not have

They stand in the data of all four programs (0xd71cb4 and 0xde3e2c were looked up in blam.exe only). No code or data in blam.exe refers to them, except
where it is said, so nothing gives their names, and they are left out instead of being named freely. The addresses are those of blam.exe. "Behind" names the file whose tables stand in front.

| Address | Behind | Contents |
|---|---|---|
| 0xd71cb4 | `objects/widgets/cloth.cpp` | a tag reference to `snd!` |
| 0xd737e0 | `items/weapon_definitions.cpp` | primary barrel, secondary barrel |
| 0xd79bdc | `objects/object_definitions.cpp` | clip, clip and normalize, scale to fit; behind it tag references to `ligh` (0xd79be8) and `cont` (0xd79bf0) |
| 0xdb84cc | `math/convex_hulls.cpp` | invalid, per vertex scenery, per pixel cluster, poop definition, poop instance; only the two field lists of the next line use it |
| 0xdb8b90, 0xdb8c80 | `structures/structure_lightmap_definitions.cpp` | two lists of fields of a lightmap section, without a block: type, flags (0xdb84dc: leave me alone please), cluster index, bitmap index; then the raw blocks and vertex buffers in the first, geometry block info and section data in the second |
| 0xdb8fe8, 0xdb8ff8 | `structures/structure_lightmap_definitions.cpp` | normal; unused |
| 0xdb9ee8 | `text/text_group.cpp` | english (default), japanese, german, french, spanish, italian, korean, chinese, portuguese |
| 0xdc82b8 | `animations/animation_definitions.cpp` | a list of fields without a block: node_index*, component flags, orientation* |
| 0xdc94ac | `animations/animation_definitions.cpp` | s_ping, h_ping, s_kill, h_kill |
| 0xdccb10 | `scenario/scenario_object_definitions.cpp` | bsp 0 to bsp 15 |
| 0xdd2ad8 | `ai/character_definitions.cpp` | never, visible target, seek cover |
| 0xddd4c0 | `ai/squads.cpp` | normal, none, random, sgt johnson, sgt lehto |
| 0xde1b6c | `sound/sound_definitions.cpp` | (empty), front_speakers, rear_speakers, center_speakers |
| 0xde3e2c | `ai/ai_scenario_definitions.cpp` | three flags of a conversation's participant: optional, has alternate, is alternate, each with an explanation |
| 0xde3e7c | `ai/ai_scenario_definitions.cpp` | friendly actor, disembodied, in player's vehicle, not in a vehicle, prefer sergeant, any actor, radio unit, radio sergeant |
| 0xdf7170 | `ai/styles.cpp` | 32 empty names |
| 0xe004d8 | `effects/decal_definitions.cpp` | primary, secondary, light, alpha-tested, water |
| 0xe2b6b4 | `game/multiplayer_event_definitions.cpp` | general, flavor, slayer, ctf, oddball, unused, king, unused, juggernaut, territories, assault |

The list of the shape types (sphere, pill, box, ... list, mopp) stands 54 to 58 times in each program, nearly always as the
copy that a header leaves in each file that includes it. Two
blocks use a copy of their own and wait for that header: `global_mopp_shape_lists_block` with `global_section_mopp_shape` (0xd9b740 to 0xd9b99c,
`geometry/geometry_definitions_new.cpp`) and a second `lists_block` (0xda3d60 to 0xda3ea4, `structures/structure_bsp_definitions.cpp`).

The tag groups of `cellular_automata.cpp` and `cellular_automata2d.cpp` are also in tool (0xd55bd0 to 0xd56508), sapien (0xd73b60 to 0xd74498) and guerilla
(0xd216b0 to 0xd21fe8), equal to ours, but without the two random seeds that follow them in blam.exe; the files are listed for blam only.
