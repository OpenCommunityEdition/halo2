/* ---------- headers */

#include "cseries/cseries.h"
#include "cseries/progress.h"
#include "errors/error_report.h"
#include "math/integer_math.h"
#include "math/real_math.h"
#include "tool/geometry/connected_geometry/connected_geometry.h"
#include "tool/geometry/connected_geometry/process/connected_geometry_plane_builder.h"

#include <stdio.h>

/* ---------- constants */

#define THIS_FILE "geometry\\connected_geometry\\process\\connected_geometry_plane_builder.cpp"

enum
{
	MAXIMUM_PLANE_BUILDER_ITERATIONS = 200,
	MAXIMUM_PLANE_BUILDER_FRAGMENTS = 200
};

static real const _plane_normal_precise_epsilon = 1e-12f;
static real const _plane_normal_robust_epsilon = 1e-6f;
static real const _plane_point_tolerance = 1.0f / 4096.0f;
static real const _add_point_distance_scale = 5.0f;
static real const _least_squares_damping = 0.005f;
static real const _move_point_error_scale = 5.0f;
static real const _move_point_tolerance_scale = 2.0f;
static real const _plane_minimum_flatness = 10.0f;
static real const _plane_maximum_thinness = 0.1f;

static real const _plane_point_converged_tolerance = 0.1f * _plane_point_tolerance;

/* ---------- macros */

#define REAL_PRECISION FLT_EPSILON

#define realpoint3dcmp(a, b) (realcmp((a)->x, (b)->x) && realcmp((a)->y, (b)->y) && realcmp((a)->z, (b)->z))

#define PLANE_GRID_BUCKET_INDEX(grid, x, y, z) ((((z) + (grid)->radius) * (grid)->width + (y) + (grid)->radius) * (grid)->width + (x) + (grid)->radius)

#define PLANE_POINT_DESIGNATOR(point_index, on_triangle) (((point_index) & LONG_MAX) | ((on_triangle) ? LONG_MIN : 0))
#define PLANE_POINT_DESIGNATOR_INDEX(designator) ((designator) & LONG_MAX)
#define PLANE_POINT_DESIGNATOR_ONTRIANGLE(designator) (((designator) & LONG_MIN) != 0)

/* ---------- code */

// part 1

void connected_plane_builder::begin()
{
	match_assert(THIS_FILE, 393, geometry);
	match_assert(THIS_FILE, 395, TEST_FLAG(geometry->status_flags, _connected_geometry_status_built_geometry_bit));
	match_assert(THIS_FILE, 397, !TEST_FLAG(geometry->status_flags, _connected_geometry_status_built_planes_bit));

	csmemset(&diagnostics, 0, sizeof(diagnostics));
}

void connected_plane_builder::end()
{
	match_assert(THIS_FILE, 407, geometry);

	SET_FLAG(geometry->status_flags, _connected_geometry_status_built_planes_bit, true);

	if (verbose)
	{
		print_diagnostics();
	}
}

void connected_plane_builder::print_merge_diagnostics(long merge_phase) const
{
	match_assert(THIS_FILE, 423, (merge_phase >= 0) && (merge_phase < NUMBER_OF_PLANE_BUILDER_MERGE_PHASES));

	printf("%s merge removed %d planes...\n",
		merge_phase == _plane_builder_merge_phase_initial ? "initial" : merge_phase == _plane_builder_merge_phase_post_split ? "post-split" : "final",
		diagnostics.merged_plane_count[merge_phase]);

	for (long grid_index = 0; grid_index < NUMBER_OF_PLANE_BUILDER_GRIDS; grid_index++)
	{
		grid_diagnostics const *grid = &diagnostics.grids[merge_phase][grid_index];

		printf("    %s grid: %d planes in %d of %d buckets\n",
			grid_index == _plane_builder_grid_normal ? "normal" : "portal",
			grid->plane_count,
			grid->buckets_filled_count,
			grid->buckets_count);
		printf("                 max %d, mean/median/mode %.2f/%.2f/%d\n",
			grid->maximum_count,
			grid->mean_count,
			grid->median_count,
			grid->mode_count);
	}
}

void connected_plane_builder::print_diagnostics() const
{
	match_assert(THIS_FILE, 445, geometry);
	match_assert(THIS_FILE, 446, TEST_FLAG(geometry->status_flags, _connected_geometry_status_built_planes_bit));

	printf("analyzed %d points (%d portal, %d/%d/%d tiny/medium/large)\n",
		diagnostics.point_count,
		diagnostics.portal_point_count,
		diagnostics.tiny_point_count,
		diagnostics.medium_point_count,
		diagnostics.large_point_count);
	printf("initial %d planes from %d triangles (%d degenerate, %d rigid, %d enforced)\n",
		diagnostics.initial_plane_count,
		diagnostics.triangle_count,
		diagnostics.degenerate_plane_count,
		diagnostics.rigid_plane_count,
		diagnostics.enforced_plane_count);
	printf("original point error avg/max %f/%f (%d point-vs-plane pairs)\n",
		diagnostics.original_average_point_error,
		diagnostics.original_maximum_point_error,
		diagnostics.original_point_plane_count);
	printf("         plane error avg/max %f/%f\n",
		diagnostics.original_average_plane_error,
		diagnostics.original_maximum_plane_error);
	print_merge_diagnostics(_plane_builder_merge_phase_initial);
	printf("convergence required %d iterations and %d splits (max/total %d/%d), had to detach %d triangles\n",
		diagnostics.iteration_count,
		diagnostics.split_plane_count,
		diagnostics.maximum_split_count,
		diagnostics.total_split_count,
		diagnostics.detached_triangle_count);
	printf("    moved %d points (%d > bsp_epsilon, %d > tolerance, max %f)\n",
		diagnostics.moved_point_count,
		diagnostics.moved_point_beyond_bsp_epsilon_count,
		diagnostics.moved_point_beyond_tolerance_count,
		diagnostics.maximum_move_distance);
	printf("    projected points:  %5d / %5d / %5d / %5d / %5d\n",
		diagnostics.projected_point_count[0],
		diagnostics.projected_point_count[1],
		diagnostics.projected_point_count[2],
		diagnostics.projected_point_count[3],
		diagnostics.projected_point_count[4]);
	printf("    unmoved points:    %5d / %5d / %5d / %5d / %5d\n",
		diagnostics.unmoved_point_count[0],
		diagnostics.unmoved_point_count[1],
		diagnostics.unmoved_point_count[2],
		diagnostics.unmoved_point_count[3],
		diagnostics.unmoved_point_count[4]);
	printf("    degenerate points: %5d / %5d / %5d / %5d / %5d\n",
		diagnostics.degenerate_point_count[0],
		diagnostics.degenerate_point_count[1],
		diagnostics.degenerate_point_count[2],
		diagnostics.degenerate_point_count[3],
		diagnostics.degenerate_point_count[4]);
	print_merge_diagnostics(_plane_builder_merge_phase_post_split);
	print_merge_diagnostics(_plane_builder_merge_phase_final);
	printf("point error: before-detach avg/max %f/%f (allowable %f)\n",
		diagnostics.average_error_before_detach,
		diagnostics.maximum_error_before_detach,
		_plane_point_tolerance);
	printf("              after-detach avg/max %f/%f\n",
		diagnostics.average_error_after_detach,
		diagnostics.maximum_error_after_detach);
	printf("final output: %d planes (portal %d)\n",
		diagnostics.final_plane_count,
		diagnostics.final_portal_plane_count);
	printf("    single-tri %d, multi-tri plane/tri/avg %d/%d/%.2f\n",
		diagnostics.single_triangle_plane_count,
		diagnostics.multitri_plane_count,
		diagnostics.multitri_triangle_count,
		diagnostics.multitri_average);
	printf("    multi-tri counts: 25q/median/75q/max %.2f/%.2f/%.2f/%d\n",
		diagnostics.multitri_lower_quartile,
		diagnostics.multitri_median,
		diagnostics.multitri_upper_quartile,
		diagnostics.multitri_maximum);
}

void connected_plane_builder::update_diagnostics()
{
	for (long point_index = 0; point_index < geometry->points.count; point_index++)
	{
		update_diagnostics_for_point(point_index);
	}
}

void connected_plane_builder::update_diagnostics_for_point(long point_index)
{
	moved_point const *point = moved_points.get_element(point_index);

	if (point->moved)
	{
		diagnostics.moved_point_count++;
		diagnostics.maximum_move_distance = MAX(diagnostics.maximum_move_distance, point->distance);

		if (point->distance > point_move_distance_tolerances.element(point_index))
		{
			diagnostics.moved_point_beyond_tolerance_count++;
		}

		if (point->distance > _plane_point_tolerance)
		{
			diagnostics.moved_point_beyond_bsp_epsilon_count++;
		}
	}

	for (long type = 0; type < NUMBER_OF_MOVED_POINT_TYPES; type++)
	{
		diagnostics.projected_point_count[type] += point->projected[type];
		diagnostics.unmoved_point_count[type] += point->unmoved[type];
		diagnostics.degenerate_point_count[type] += point->degenerate[type];
	}
}

void connected_plane_builder::remove_point_from_plane(long point_designator, long plane_index)
{
	point_plane_set *plane_set = point_plane_sets.get_element(PLANE_POINT_DESIGNATOR_INDEX(point_designator));
	bool found = false;
	long index;

	for (index = 0; index < plane_set->enforced_plane_indices.count; index++)
	{
		if (plane_set->enforced_plane_indices.element(index) == plane_index)
		{
			plane_set->enforced_plane_indices.delete_element(index);
			found = true;
			break;
		}
	}

	match_assert(THIS_FILE, 1586, found);

	if (PLANE_POINT_DESIGNATOR_ONTRIANGLE(point_designator))
	{
		found = false;

		for (index = 0; index < plane_set->triangle_plane_indices.count; index++)
		{
			if (plane_set->triangle_plane_indices.element(index) == plane_index)
			{
				plane_set->triangle_plane_indices.delete_element(index);
				found = true;
				break;
			}
		}

		match_assert(THIS_FILE, 1604, found);
	}
}

void connected_plane_builder::remove_triangle_from_plane(long triangle_index)
{
	connected_triangle *triangle = geometry->triangles.get_element(triangle_index);
	long plane_index = TRIANGLE_PLANE_DESIGNATOR_INDEX(triangle->plane_designator);
	planar_geometry *plane = planes.get_element(plane_index);
	real_point3d const *positions[k_vertices_per_triangle_count];
	long point_indices[k_vertices_per_triangle_count];
	bool points_still_on_plane[k_vertices_per_triangle_count];
	bool found_points[k_vertices_per_triangle_count];
	long vertex_num;
	long index;

	for (vertex_num = 0; vertex_num < k_vertices_per_triangle_count; vertex_num++)
	{
		connected_vertex const *vertex = geometry->vertices.get_element(triangle->vertex_indices[vertex_num]);
		connected_point const *point = geometry->points.get_element(vertex->point_index);

		point_indices[vertex_num] = vertex->point_index;
		positions[vertex_num] = &point->position;
		points_still_on_plane[vertex_num] = false;

		for (long vertex_index_index = 0; vertex_index_index < point->associated_vertex_indices.count; vertex_index_index++)
		{
			connected_vertex const *other_vertex = geometry->vertices.get_element(point->associated_vertex_indices.element(vertex_index_index));

			for (long designator_index = 0; designator_index < other_vertex->associated_triangle_designators.count; designator_index++)
			{
				long other_triangle_index = VERTEX_TRIANGLE_DESIGNATOR_INDEX(other_vertex->associated_triangle_designators.element(designator_index));
				connected_triangle const *other_triangle = geometry->triangles.get_element(other_triangle_index);

				if (other_triangle_index != triangle_index
					&& other_triangle->plane_designator != NONE
					&& TRIANGLE_PLANE_DESIGNATOR_INDEX(other_triangle->plane_designator) == plane_index)
				{
					points_still_on_plane[vertex_num] = true;
					break;
				}
			}
		}
	}

	found_points[0] = found_points[1] = found_points[2] = false;

	for (index = 0; index < plane->point_designators.count; index++)
	{
		long point_designator = plane->point_designators.element(index);
		long point_index = PLANE_POINT_DESIGNATOR_INDEX(point_designator);

		for (vertex_num = 0; vertex_num < k_vertices_per_triangle_count; vertex_num++)
		{
			if (point_index == point_indices[vertex_num])
			{
				match_assert(THIS_FILE, 1682, PLANE_POINT_DESIGNATOR_ONTRIANGLE(point_designator));

				if (!points_still_on_plane[vertex_num])
				{
					point_plane_set *plane_set = point_plane_sets.get_element(point_index);

					plane->point_designators.element(index) = PLANE_POINT_DESIGNATOR(point_index, false);
					remove_point_from_plane_fit_information(&plane->allpoint_plane_fit, point_indices[vertex_num], positions[vertex_num]);
					remove_point_from_plane_fit_information(&plane->original_plane_fit, point_indices[vertex_num], positions[vertex_num]);

					if (plane->enforced)
					{
						bool found = false;

						for (long plane_index_index = 0; plane_index_index < plane_set->triangle_plane_indices.count; plane_index_index++)
						{
							if (plane_set->triangle_plane_indices.element(plane_index_index) == plane_index)
							{
								plane_set->triangle_plane_indices.delete_element(plane_index_index);
								found = true;
								break;
							}
						}

						match_assert(THIS_FILE, 1711, found);
					}
				}

				match_assert(THIS_FILE, 1715, !found_points[vertex_num]);
				found_points[vertex_num] = true;
				break;
			}
		}
	}

	{
		bool found = false;

		for (index = 0; index < plane->triangle_indices.count; index++)
		{
			if (plane->triangle_indices.element(index) == triangle_index)
			{
				plane->triangle_indices.delete_element(index);
				found = true;
				break;
			}
		}

		match_assert(THIS_FILE, 1737, found);
	}

	triangle->plane_designator = NONE;

	if (plane->enforced && plane_index != current_plane_index && plane->triangle_indices.count <= 1)
	{
		plane->enforced = false;
		diagnostics.enforced_plane_count--;

		for (index = 0; index < plane->point_designators.count; index++)
		{
			remove_point_from_plane(plane->point_designators.element(index), plane_index);
		}
	}
}

void connected_plane_builder::add_plane_to_grid(long plane_index, plane_merge_info const *merge_info, plane_grid *grid) const
{
	match_assert(THIS_FILE, 2147, planes.is_valid_index(plane_index));
	match_assert(THIS_FILE, 2148, merge_info);
	match_assert(THIS_FILE, 2149, grid);

	for (long side = 0; side < 2; side++)
	{
		real sign = side == 0 ? 1.0f : -1.0f;
		real scale = 1.0f / grid->cell_size;
		long grid_coordinates[3];

		grid_coordinates[_x] = real_to_long_floor(scale * merge_info->plane.n.i * sign + 0.5f);
		grid_coordinates[_y] = real_to_long_floor(scale * merge_info->plane.n.j * sign + 0.5f);
		grid_coordinates[_z] = real_to_long_floor(scale * merge_info->plane.n.k * sign + 0.5f);

		match_assert(THIS_FILE, 2159, (grid_coordinates[_x] >= -grid->radius) && (grid_coordinates[_x] <= +grid->radius));
		match_assert(THIS_FILE, 2160, (grid_coordinates[_y] >= -grid->radius) && (grid_coordinates[_y] <= +grid->radius));
		match_assert(THIS_FILE, 2161, (grid_coordinates[_z] >= -grid->radius) && (grid_coordinates[_z] <= +grid->radius));

		plane_bucket *bucket = grid->buckets.get_element(PLANE_GRID_BUCKET_INDEX(grid, grid_coordinates[_x], grid_coordinates[_y], grid_coordinates[_z]));
		plane_bucket_entry *entry = bucket->entries.get_new_element();

		entry->plane_index = plane_index;
		entry->merge_info = *merge_info;
	}
}

void connected_plane_builder::calculate_bucket_grid_diagnostics(plane_grid const *grid, grid_diagnostics *diagnostics) const
{
	array_template<long> bucket_counts;
	long bucket_index;

	for (bucket_index = 0; bucket_index < grid->buckets.count; bucket_index++)
	{
		plane_bucket const *bucket = grid->buckets.get_element(bucket_index);

		diagnostics->buckets_count++;
		diagnostics->plane_count += bucket->entries.count;
		diagnostics->maximum_count = MAX(diagnostics->maximum_count, bucket->entries.count);

		if (bucket->entries.count > 0)
		{
			diagnostics->buckets_filled_count++;
		}
	}

	bucket_counts.resize(diagnostics->maximum_count + 1);

	for (bucket_index = 0; bucket_index < grid->buckets.count; bucket_index++)
	{
		plane_bucket const *bucket = grid->buckets.get_element(bucket_index);

		if (bucket->entries.count > 0)
		{
			bucket_counts.element(bucket->entries.count)++;
		}
	}

	if (diagnostics->buckets_count > 0)
	{
		long cumulative_bucket_count = 0;
		long mode_bucket_count = 0;
		long median_bucket_count;

		diagnostics->mean_count = diagnostics->buckets_filled_count ? (real)diagnostics->plane_count / diagnostics->buckets_filled_count : 0.0f;
		median_bucket_count = diagnostics->buckets_filled_count / 2;

		for (long count = 1; count <= diagnostics->maximum_count; count++)
		{
			long bucket_count = bucket_counts.element(count);

			if (bucket_count > mode_bucket_count)
			{
				diagnostics->mode_count = count;
				mode_bucket_count = bucket_count;
			}

			if (cumulative_bucket_count <= median_bucket_count && cumulative_bucket_count + bucket_count > median_bucket_count)
			{
				diagnostics->median_count = count + (real)(median_bucket_count - cumulative_bucket_count) / bucket_count;
			}

			cumulative_bucket_count += bucket_count;
		}

		match_assert(THIS_FILE, 2365, cumulative_bucket_count == diagnostics->buckets_filled_count);
	}
}

void connected_plane_builder::find_correct_planes()
{
	long point_count = 0;
	real total_point_error = 0.0f;
	real total_plane_error = 0.0f;
	real maximum_point_error = 0.0f;
	real maximum_plane_error = 0.0f;

	progress_new("finding correct planes");

	for (long plane_index = 0; plane_index < planes.count; plane_index++)
	{
		planar_geometry *plane = planes.get_element(plane_index);
		real tolerance = plane_point_tolerance(&plane->original_plane);
		real plane_error = 0.0f;

		progress_update(plane_index, planes.count);

		for (long index = 0; index < plane->point_designators.count; index++)
		{
			long point_designator = plane->point_designators.element(index);

			if (PLANE_POINT_DESIGNATOR_ONTRIANGLE(point_designator))
			{
				connected_point const *point = geometry->points.get_element(PLANE_POINT_DESIGNATOR_INDEX(point_designator));
				real point_error = fabs(plane3d_distance_to_point(&plane->original_plane, &point->position));

				plane_error = MAX(plane_error, point_error);

				point_count++;
				total_point_error += point_error;
				maximum_point_error = MAX(maximum_point_error, point_error);
			}
		}

		plane->originally_correct = plane_error < tolerance;

		total_plane_error += plane_error;
		maximum_plane_error = MAX(maximum_plane_error, plane_error);
	}

	progress_done();

	if (planes.count > 0 && point_count > 0)
	{
		diagnostics.original_point_plane_count = point_count;
		diagnostics.original_average_point_error = total_point_error / point_count;
		diagnostics.original_maximum_point_error = maximum_point_error;
		diagnostics.original_average_plane_error = total_plane_error / planes.count;
		diagnostics.original_maximum_plane_error = maximum_plane_error;
	}
}

void connected_plane_builder::reset_movement_pass()
{
	finished_point_bitvector.resize(BIT_VECTOR_SIZE_IN_LONGS(geometry->points.count));
	changed_plane_bitvector.resize(BIT_VECTOR_SIZE_IN_LONGS(planes.count));
	finished_point_bitvector.bit_vector_clear();
	changed_plane_bitvector.bit_vector_set();
}

void connected_plane_builder::begin_move_pass(long pass_index)
{
	incorrect_plane_count = 0;

	for (long plane_index = 0; plane_index < planes.count; plane_index++)
	{
		planar_geometry *plane = planes.get_element(plane_index);

		plane->incorrect = false;
		plane->maximum_error = 0.0f;
	}

	triangle_planes_only_point_bitvector.resize(geometry->points.count);
	accepted_point_bitvector.resize(geometry->points.count);
	point_on_planes_bitvector.resize(geometry->points.count);
	triangle_planes_only_point_bitvector.bit_vector_clear();
	accepted_point_bitvector.bit_vector_clear();
	point_on_planes_bitvector.bit_vector_set();
}

long connected_plane_builder::accept_points()
{
	long accepted_point_count = 0;

	for (long point_index = 0; point_index < geometry->points.count; point_index++)
	{
		if (!accepted_point_bitvector.bit_vector_test_flag(point_index) && point_on_planes_bitvector.bit_vector_test_flag(point_index))
		{
			accepted_point_bitvector.bit_vector_set_flag(point_index, true);
			accepted_point_count++;
		}
	}

	return accepted_point_count;
}

void connected_plane_builder::find_incorrect_planes()
{
	for (long plane_index = 0; plane_index < planes.count; plane_index++)
	{
		planar_geometry *plane = planes.get_element(plane_index);

		plane->point_count = 0;
		plane->total_point_error = 0.0f;
		plane->maximum_point_error = 0.0f;
		plane->incorrect_point_indices.clear();
	}

	for (long point_index = 0; point_index < geometry->points.count; point_index++)
	{
		moved_point const *point = moved_points.get_element(point_index);

		if (!point->on_planes)
		{
			point_plane_set const *plane_set = point_plane_sets.get_element(point_index);
			long worst_plane_index = NONE;
			real worst_error = _plane_point_tolerance;

			for (long index = 0; index < plane_set->triangle_plane_indices.count; index++)
			{
				long plane_index = plane_set->triangle_plane_indices.element(index);
				planar_geometry *plane = planes.get_element(plane_index);
				real error = fabs(plane3d_distance_to_point(&plane->original_plane, &point->original_position));

				plane->point_count++;
				plane->total_point_error += point->error;
				plane->maximum_point_error = MAX(plane->maximum_point_error, point->error);

				if (plane->enforced && error > worst_error)
				{
					worst_error = error;
					worst_plane_index = plane_index;
				}
			}

			if (worst_plane_index != NONE)
			{
				planes.get_element(worst_plane_index)->incorrect_point_indices.new_element() = point_index;
			}
		}
	}
}

bool connected_plane_builder::should_move_point(real_point3d const *original_position, real_point3d const *solution_position, long plane_count, real original_error, real solution_error, real distance, real distance_tolerance) const
{
	if (original_error > _plane_point_tolerance && solution_error < _plane_point_tolerance && distance < distance_tolerance)
	{
		return true;
	}

	if (distance < _move_point_tolerance_scale * distance_tolerance && distance < _move_point_error_scale * (original_error - solution_error))
	{
		return true;
	}

	return false;
}

void connected_plane_builder::move_point_1plane(moved_point *point, long plane_index) const
{
	planar_geometry const *plane = planes.get_element(plane_index);
	real distance;

	find_closest_point_on_1plane(&point->original_position, &plane->original_plane, &distance, &point->solution_position);

	distance = fabs(distance);
	point->original_error = distance;
	point->solution_error = 0.0f;
	point->distance = distance;

	if (should_move_point(&point->original_position, &point->solution_position, 1, point->original_error, point->solution_error, point->distance, point->distance_tolerance))
	{
		point->projected[1] = true;
		point->moved = true;
	}
	else
	{
		point->unmoved[1] = true;
		point->moved = false;
	}
}

void connected_plane_builder::move_point_2plane(moved_point *point, long plane_index0, long plane_index1) const
{
	planar_geometry const *plane0 = planes.get_element(plane_index0);
	planar_geometry const *plane1 = planes.get_element(plane_index1);
	real distance0;
	real distance1;

	if (find_closest_point_on_2planes(&point->original_position, &plane0->original_plane, &plane1->original_plane, &distance0, &distance1, &point->solution_position))
	{
		point->distance = distance3d(&point->original_position, &point->solution_position);
		point->original_error = MAX(fabs(distance0), fabs(distance1));
		point->solution_error = 0.0f;

		if (should_move_point(&point->original_position, &point->solution_position, 2, point->original_error, point->solution_error, point->distance, point->distance_tolerance))
		{
			point->projected[2] = true;
			point->moved = true;
		}
		else
		{
			point->unmoved[2] = true;
			point->moved = false;
		}
	}
	else
	{
		point->degenerate[2] = true;
		move_point_1plane(point, plane_index0);
	}
}

void connected_plane_builder::move_point_3plane(moved_point *point, long plane_index0, long plane_index1, long plane_index2) const
{
	planar_geometry const *plane0 = planes.get_element(plane_index0);
	planar_geometry const *plane1 = planes.get_element(plane_index1);
	planar_geometry const *plane2 = planes.get_element(plane_index2);
	real distance0;
	real distance1;
	real distance2;
	long plane_to_discard;

	if (find_closest_point_on_3planes(&point->original_position, &plane0->original_plane, &plane1->original_plane, &plane2->original_plane, &distance0, &distance1, &distance2, &point->solution_position, &plane_to_discard))
	{
		point->distance = distance3d(&point->original_position, &point->solution_position);
		point->original_error = MAX(fabs(distance0), MAX(fabs(distance1), fabs(distance2)));
		point->solution_error = 0.0f;

		if (should_move_point(&point->original_position, &point->solution_position, 3, point->original_error, point->solution_error, point->distance, point->distance_tolerance))
		{
			point->projected[3] = true;
			point->moved = true;
		}
		else
		{
			point->unmoved[3] = true;
			point->moved = false;
		}
	}
	else
	{
		point->degenerate[3] = true;

		/* an original bug: always the first plane is discarded */
		switch (plane_to_discard)
		{
		case 0:
		case 1:
		case 2:
			move_point_2plane(point, plane_index1, plane_index2);
			break;

		default:
			match_unreachable(THIS_FILE, 3331);
			break;
		}
	}
}

bool connected_plane_builder::least_squares_solve_point_on_plane_equations(real sum_ii, real sum_jj, real sum_kk, real sum_ij, real sum_jk, real sum_ik, real sum_id, real sum_jd, real sum_kd, real_point3d *solution) const
{
	real_matrix3x3 matrix;
	real_vector3d vector;

	match_assert(THIS_FILE, 3392, solution);

	matrix.forward.i = sum_ii;
	matrix.forward.j = sum_ij;
	matrix.forward.k = sum_ik;
	matrix.left.i = sum_ij;
	matrix.left.j = sum_jj;
	matrix.left.k = sum_jk;
	matrix.up.i = sum_ik;
	matrix.up.j = sum_jk;
	matrix.up.k = sum_kk;

	vector.i = sum_id;
	vector.j = sum_jd;
	vector.k = sum_kd;

	return linear_equation_solve_3x3(&matrix, &vector, (real_vector3d *)solution);
}

/* damped, so that the point stays near where it is where the planes do not determine it */
bool connected_plane_builder::least_squares_find_point_on_planes(array_template<real_plane3d> *plane_equations, real_point3d const *starting_point, real_point3d *position) const
{
	real sum_ii = 0.0f;
	real sum_jj = 0.0f;
	real sum_kk = 0.0f;
	real sum_ij = 0.0f;
	real sum_jk = 0.0f;
	real sum_ik = 0.0f;
	real sum_id = 0.0f;
	real sum_jd = 0.0f;
	real sum_kd = 0.0f;
	real maximum_error = 0.0f;

	match_assert(THIS_FILE, 3433, plane_equations);
	match_assert(THIS_FILE, 3434, starting_point);
	match_assert(THIS_FILE, 3435, position);

	for (long index = 0; index < plane_equations->count; index++)
	{
		real_plane3d *plane = plane_equations->get_element(index);
		real error;

		plane->d = -plane3d_distance_to_point(plane, starting_point);

		sum_ii += plane->n.i * plane->n.i;
		sum_jj += plane->n.j * plane->n.j;
		sum_kk += plane->n.k * plane->n.k;
		sum_ij += plane->n.i * plane->n.j;
		sum_jk += plane->n.j * plane->n.k;
		sum_ik += plane->n.i * plane->n.k;
		sum_id += plane->n.i * plane->d;
		sum_jd += plane->n.j * plane->d;
		sum_kd += plane->n.k * plane->d;

		error = fabs(plane3d_distance_to_point(plane, starting_point));
		maximum_error = MAX(maximum_error, error);
	}

	sum_ii += _least_squares_damping;
	sum_jj += _least_squares_damping;
	sum_kk += _least_squares_damping;

	if (least_squares_solve_point_on_plane_equations(sum_ii, sum_jj, sum_kk, sum_ij, sum_jk, sum_ik, sum_id, sum_jd, sum_kd, position))
	{
		position->x += starting_point->x;
		position->y += starting_point->y;
		position->z += starting_point->z;

		return true;
	}

	return false;
}

void connected_plane_builder::move_point_multiplane(moved_point *point, array_template<long> const *plane_indices) const
{
	array_template<real_plane3d> plane_equations;
	long index;

	match_assert(THIS_FILE, 3533, plane_indices->count >= 2);

	plane_equations.resize(plane_indices->count);
	point->original_error = 0.0f;

	for (index = 0; index < plane_indices->count; index++)
	{
		planar_geometry const *plane = planes.get_element(plane_indices->element(index));
		real error;

		plane_equations.element(index) = plane->original_plane;

		error = fabs(plane3d_distance_to_point(&plane->original_plane, &point->original_position));
		point->original_error = MAX(point->original_error, error);
	}

	if (least_squares_find_point_on_planes(&plane_equations, &point->original_position, &point->solution_position))
	{
		point->solution_error = 0.0f;

		for (index = 0; index < plane_indices->count; index++)
		{
			planar_geometry const *plane = planes.get_element(plane_indices->element(index));
			real error = fabs(plane3d_distance_to_point(&plane->original_plane, &point->solution_position));

			point->solution_error = MAX(point->solution_error, error);
		}

		match_assert(THIS_FILE, 3567, point->solution_error <= 10.0f * point->original_error);

		point->distance = distance3d(&point->original_position, &point->solution_position);

		if (should_move_point(&point->original_position, &point->solution_position, plane_indices->count, point->original_error, point->solution_error, point->distance, point->distance_tolerance))
		{
			point->projected[4] = true;
			point->moved = true;
		}
		else
		{
			point->unmoved[4] = true;
			point->moved = false;
		}
	}
	else
	{
		if (plane_indices->count >= 3)
		{
			move_point_3plane(point, plane_indices->element(0), plane_indices->element(1), plane_indices->element(2));
		}
		else
		{
			move_point_2plane(point, plane_indices->element(0), plane_indices->element(1));
		}

		point->degenerate[4] = true;
	}
}

void connected_plane_builder::move_point_to_planes(real_point3d const *position, bool portal, real distance_tolerance, array_template<long> const *plane_indices, moved_point *point) const
{
	match_assert(THIS_FILE, 3622, position);
	match_assert(THIS_FILE, 3623, plane_indices);
	match_assert(THIS_FILE, 3624, point);

	csmemset(point, 0, sizeof(moved_point));
	point->original_position = *position;
	point->portal = portal;
	point->plane_count = plane_indices->count;
	point->distance_tolerance = distance_tolerance;

	switch (plane_indices->count)
	{
	case 0:
		point->solution_position = point->original_position;
		point->original_error = point->solution_error = 0.0f;
		point->distance = 0.0f;
		point->unmoved[0] = true;
		point->moved = false;
		break;

	case 1:
		move_point_1plane(point, plane_indices->element(0));
		break;

	case 2:
		move_point_2plane(point, plane_indices->element(0), plane_indices->element(1));
		break;

	case 3:
		move_point_3plane(point, plane_indices->element(0), plane_indices->element(1), plane_indices->element(2));
		break;

	default:
		move_point_multiplane(point, plane_indices);
		break;
	}

	if (plane_indices->count >= 2 && plane_indices->count <= 3)
	{
		if (point->moved ? point->distance >= point->distance_tolerance : point->error >= _plane_point_converged_tolerance)
		{
			move_point_multiplane(point, plane_indices);
		}
	}

	if (point->moved)
	{
		point->position = point->solution_position;
		point->error = point->solution_error;
	}
	else
	{
		point->position = point->original_position;
		point->error = point->original_error;
	}

	point->on_planes = point->error < _plane_point_tolerance;
}

void connected_plane_builder::move_points(long pass_index)
{
	char description[256];

	_snprintf(description, sizeof(description), "pass %3d/%2d - moving points", diagnostics.iteration_count, pass_index);
	progress_new(description);

	for (long point_index = 0; point_index < geometry->points.count; point_index++)
	{
		point_plane_set const *plane_set = point_plane_sets.get_element(point_index);
		connected_point const *point = geometry->points.get_element(point_index);
		moved_point *moved = moved_points.get_element(point_index);
		bool portal = portal_point_bitvector.bit_vector_test_flag(point_index);
		real distance_tolerance = point_move_distance_tolerances.element(point_index);

		progress_update(point_index, geometry->points.count);

		if (!finished_point_bitvector.bit_vector_test_flag(point_index))
		{
			bool triangle_planes_only = triangle_planes_only_point_bitvector.bit_vector_test_flag(point_index);

			if (!triangle_planes_only)
			{
				move_point_to_planes(&point->position, portal, distance_tolerance, &plane_set->enforced_plane_indices, moved);

				if (!moved->on_planes && plane_set->triangle_plane_indices.count < moved->plane_count)
				{
					triangle_planes_only = true;
				}
			}

			if (triangle_planes_only)
			{
				move_point_to_planes(&point->position, portal, distance_tolerance, &plane_set->triangle_plane_indices, moved);
			}

			point_on_planes_bitvector.bit_vector_set_flag(point_index, moved->on_planes);

			for (long index = 0; index < plane_set->triangle_plane_indices.count; index++)
			{
				changed_plane_bitvector.bit_vector_set_flag(plane_set->triangle_plane_indices.element(index), true);
			}
		}
	}

	progress_done();

	SET_FLAG(status_flags, _plane_builder_status_moved_points_bit, true);
}

void connected_plane_builder::clear_plane_fit_information(plane_fit_info *fit_info) const
{
	match_assert(THIS_FILE, 3801, fit_info);

	fit_info->point_indices.clear();
	fit_info->points.clear();
	fit_info->sum = *global_origin3d;
	fit_info->sum_xx = fit_info->sum_yy = fit_info->sum_zz = 0.0f;
	fit_info->sum_xy = fit_info->sum_yz = fit_info->sum_xz = 0.0f;
}

void connected_plane_builder::copy_plane_fit_information(plane_fit_info *dest_fit, plane_fit_info const *src_fit) const
{
	match_assert(THIS_FILE, 3817, dest_fit && src_fit);

	dest_fit->point_indices.copy_from(&src_fit->point_indices);
	dest_fit->points.copy_from(&src_fit->points);
	dest_fit->sum = src_fit->sum;
	dest_fit->sum_xx = src_fit->sum_xx;
	dest_fit->sum_yy = src_fit->sum_yy;
	dest_fit->sum_zz = src_fit->sum_zz;
	dest_fit->sum_xy = src_fit->sum_xy;
	dest_fit->sum_yz = src_fit->sum_yz;
	dest_fit->sum_xz = src_fit->sum_xz;
}

void connected_plane_builder::add_point_to_plane_fit_information(plane_fit_info *fit_info, long point_index, real_point3d const *point) const
{
	match_assert(THIS_FILE, 3838, fit_info);
	match_assert(THIS_FILE, 3839, point);

	fit_info->point_indices.new_element() = point_index;
	fit_info->points.new_element() = *point;

	fit_info->sum.x += point->x;
	fit_info->sum.y += point->y;
	fit_info->sum.z += point->z;
	fit_info->sum_xx += point->x * point->x;
	fit_info->sum_yy += point->y * point->y;
	fit_info->sum_zz += point->z * point->z;
	fit_info->sum_xy += point->x * point->y;
	fit_info->sum_yz += point->y * point->z;
	fit_info->sum_xz += point->x * point->z;
}

void connected_plane_builder::remove_point_from_plane_fit_information(plane_fit_info *fit_info, long point_index, real_point3d const *point) const
{
	match_assert(THIS_FILE, 3860, fit_info);
	match_assert(THIS_FILE, 3861, point);

	for (long point_index_index = 0; point_index_index < fit_info->points.count; point_index_index++)
	{
		if (*fit_info->point_indices.get_element(point_index_index) == point_index)
		{
			match_assert(THIS_FILE, 3873, realpoint3dcmp(point, fit_info->points.get_element(point_index_index)));

			fit_info->point_indices.delete_element(point_index_index);
			fit_info->points.delete_element(point_index_index);
			break;
		}
	}

	fit_info->sum.x -= point->x;
	fit_info->sum.y -= point->y;
	fit_info->sum.z -= point->z;
	fit_info->sum_xx -= point->x * point->x;
	fit_info->sum_yy -= point->y * point->y;
	fit_info->sum_zz -= point->z * point->z;
	fit_info->sum_xy -= point->x * point->y;
	fit_info->sum_yz -= point->y * point->z;
	fit_info->sum_xz -= point->x * point->z;
}

bool connected_plane_builder::find_plane_normal_by_singular_value_decomposition(array_template<real_point3d> const *points, real_point3d const *centroid, bool force_plane_generation, real_vector3d *out_normal) const
{
	array_template<real_vector3d> relative_points;
	array_template<real> range_basis_matrix;
	array_template<real> nullspace_basis_matrix;
	real singular_values[3];
	bool success = false;

	relative_points.resize(points->count);

	for (long point_index = 0; point_index < points->count; point_index++)
	{
		vector_from_points3d(centroid, points->get_element(point_index), relative_points.get_element(point_index));
	}

	range_basis_matrix.resize(3 * points->count);
	nullspace_basis_matrix.resize(3 * 3);

	if (singular_value_decomposition((real const *)relative_points.elements, points->count, 3, singular_values, (real *)range_basis_matrix.elements, (real *)nullspace_basis_matrix.elements))
	{
		long largest;
		long middle;
		long smallest;
		real flatness;
		real thinness;

		if (fabs(singular_values[1]) > fabs(singular_values[2]))
		{
			if (fabs(singular_values[0]) > fabs(singular_values[1]))
			{
				largest = 0;
				middle = 1;
				smallest = 2;
			}
			else if (fabs(singular_values[0]) > fabs(singular_values[2]))
			{
				largest = 1;
				middle = 0;
				smallest = 2;
			}
			else
			{
				largest = 1;
				middle = 2;
				smallest = 0;
			}
		}
		else
		{
			if (fabs(singular_values[0]) > fabs(singular_values[2]))
			{
				largest = 0;
				middle = 2;
				smallest = 1;
			}
			else if (fabs(singular_values[0]) > fabs(singular_values[1]))
			{
				largest = 2;
				middle = 0;
				smallest = 1;
			}
			else
			{
				largest = 2;
				middle = 1;
				smallest = 0;
			}
		}

		flatness = fabs(singular_values[smallest]) < _real_epsilon ? REAL_MAX : fabs(singular_values[largest]) / fabs(singular_values[smallest]);
		thinness = fabs(singular_values[middle]) < _real_epsilon ? 1.0f : fabs(singular_values[smallest]) / fabs(singular_values[middle]);

		if ((flatness > _plane_minimum_flatness && thinness < _plane_maximum_thinness) || force_plane_generation)
		{
			out_normal->i = nullspace_basis_matrix.element(smallest);
			out_normal->j = nullspace_basis_matrix.element(3 + smallest);
			out_normal->k = nullspace_basis_matrix.element(6 + smallest);
			match_assert_valid_realcmp(THIS_FILE, 4091, magnitude3d(out_normal), 1.0f);

			success = true;
		}
	}

	return success;
}

bool connected_plane_builder::least_squares_fit_plane_through_points(plane_fit_info const *fit_info, real_plane3d const *original_plane, bool force_plane_generation, real_plane3d *out_plane) const
{
	bool success = false;
	real_point3d centroid;
	real scale;

	match_assert(THIS_FILE, 4118, fit_info);
	match_assert(THIS_FILE, 4119, fit_info->points.count >= 3);
	match_assert(THIS_FILE, 4120, out_plane);

	scale = 1.0f / fit_info->points.count;
	centroid.x = scale * fit_info->sum.x;
	centroid.y = scale * fit_info->sum.y;
	centroid.z = scale * fit_info->sum.z;

	if (find_plane_normal_by_singular_value_decomposition(&fit_info->points, &centroid, force_plane_generation, &out_plane->n))
	{
		out_plane->d = dot_product3d((real_vector3d const *)&centroid, &out_plane->n);

		if (original_plane && dot_product3d(&out_plane->n, &original_plane->n) < 0.0f)
		{
			plane3d_negate(out_plane, out_plane);
		}

		success = true;
	}

	match_assert(THIS_FILE, 4234, success || !force_plane_generation);

	return success;
}

bool connected_plane_builder::rebuild_plane_equation(long plane_index)
{
	planar_geometry *plane = planes.get_element(plane_index);
	real maximum_error = 0.0f;
	real maximum_original_error = 0.0f;
	real tolerance;
	long index;

	clear_plane_fit_information(&plane->plane_fit);

	for (index = 0; index < plane->point_designators.count; index++)
	{
		long point_designator = plane->point_designators.element(index);

		if (PLANE_POINT_DESIGNATOR_ONTRIANGLE(point_designator))
		{
			long point_index = PLANE_POINT_DESIGNATOR_INDEX(point_designator);

			add_point_to_plane_fit_information(&plane->plane_fit, point_index, &moved_points.get_element(point_index)->position);
		}
	}

	if (plane->plane_fit.points.count <= 3 || !least_squares_fit_plane_through_points(&plane->plane_fit, &plane->original_plane, false, &plane->plane))
	{
		if (plane->triangle_indices.count == 0)
		{
			build_triangle_plane(plane->starting_triangle_index, true, &plane->plane);

			if (dot_product3d(&plane->plane.n, &plane->original_plane.n) < 0.0f)
			{
				plane3d_negate(&plane->plane, &plane->plane);
			}
		}
		else
		{
			/* the plane of the triangle that is closest to the original plane */
			real best_dot_product = REAL_MIN;

			for (index = 0; index < plane->triangle_indices.count; index++)
			{
				long triangle_index = plane->triangle_indices.element(index);
				connected_triangle const *triangle = geometry->triangles.get_element(triangle_index);
				real_plane3d triangle_plane;
				real dot_product;

				match_assert(THIS_FILE, 4345, TRIANGLE_PLANE_DESIGNATOR_INDEX(triangle->plane_designator) == plane_index);

				build_triangle_plane(triangle_index, true, &triangle_plane);

				if (TRIANGLE_PLANE_DESIGNATOR_REVERSED(triangle->plane_designator))
				{
					plane3d_negate(&triangle_plane, &triangle_plane);
				}

				dot_product = dot_product3d(&triangle_plane.n, &plane->original_plane.n);

				if (dot_product > best_dot_product)
				{
					best_dot_product = dot_product;
					plane->plane = triangle_plane;
				}
			}
		}
	}

	tolerance = plane_point_tolerance(&plane->plane);

	for (index = 0; index < plane->triangle_indices.count; index++)
	{
		connected_triangle const *triangle = geometry->triangles.get_element(plane->triangle_indices.element(index));
		real triangle_error = 0.0f;
		real original_triangle_error = 0.0f;

		for (long vertex_index_index = 0; vertex_index_index < k_vertices_per_triangle_count; vertex_index_index++)
		{
			connected_vertex const *vertex = geometry->vertices.get_element(triangle->vertex_indices[vertex_index_index]);
			moved_point const *point = moved_points.get_element(vertex->point_index);
			real error = fabs(plane3d_distance_to_point(&plane->plane, &point->position));
			real original_error = fabs(plane3d_distance_to_point(&plane->original_plane, &point->position));

			triangle_error = MAX(triangle_error, error);
			original_triangle_error = MAX(original_triangle_error, original_error);
		}

		maximum_error = MAX(maximum_error, triangle_error);
		maximum_original_error = MAX(maximum_original_error, original_triangle_error);
	}

	plane->incorrect = maximum_error > tolerance;
	plane->maximum_error = maximum_error;
	incorrect_plane_count += plane->incorrect;

	return plane->incorrect;
}

void connected_plane_builder::rebuild_plane_equations(long pass_index)
{
	char description[256];

	_snprintf(description, sizeof(description), "pass %3d/%2d - moving planes", diagnostics.iteration_count, pass_index);
	progress_new(description);

	incorrect_plane_count = 0;

	for (long plane_index = 0; plane_index < planes.count; plane_index++)
	{
		planar_geometry const *plane = planes.get_element(plane_index);

		progress_update(plane_index, planes.count);

		if (changed_plane_bitvector.bit_vector_test_flag(plane_index) && rebuild_plane_equation(plane_index))
		{
			for (long index = 0; index < plane->point_designators.count; index++)
			{
				long point_index = PLANE_POINT_DESIGNATOR_INDEX(plane->point_designators.element(index));

				triangle_planes_only_point_bitvector.bit_vector_set_flag(point_index, true);
				finished_point_bitvector.bit_vector_set_flag(point_index, false);
			}
		}
	}

	progress_done();
}

void connected_plane_builder::split_find_plane_segment_recursive(long plane_index, long triangle_index, real_plane3d const *original_plane, real *maximum_original_error, real_plane3d const *plane, real *maximum_error, array_template<unsigned long> *triangle_touched_bitvector) const
{
	connected_triangle const *triangle = geometry->triangles.get_element(triangle_index);
	bool portal = geometry->materials.get_element(triangle->material_index)->type == _connected_material_type_portal;
	real triangle_error = 0.0f;
	real original_triangle_error = 0.0f;

	match_assert(THIS_FILE, 4585, TRIANGLE_PLANE_DESIGNATOR_INDEX(triangle->plane_designator) == plane_index);
	match_assert(THIS_FILE, 4586, !triangle_touched_bitvector->bit_vector_test_flag(triangle_index));

	triangle_touched_bitvector->bit_vector_set_flag(triangle_index, true);

	for (long vertex_index_index = 0; vertex_index_index < k_vertices_per_triangle_count; vertex_index_index++)
	{
		connected_vertex const *vertex = geometry->vertices.get_element(triangle->vertex_indices[vertex_index_index]);
		connected_point const *point = geometry->points.get_element(vertex->point_index);
		real original_error = fabs(plane3d_distance_to_point(original_plane, &point->position));
		real error = fabs(plane3d_distance_to_point(plane, &point->position));

		triangle_error = MAX(triangle_error, error);
		original_triangle_error = MAX(original_triangle_error, original_error);
	}

	*maximum_original_error = MAX(*maximum_original_error, original_triangle_error);
	*maximum_error = MAX(*maximum_error, triangle_error);

	for (long edge_index_index = 0; edge_index_index < k_edges_per_triangle_count; edge_index_index++)
	{
		connected_edge const *edge = geometry->edges.get_element(TRIANGLE_EDGE_DESIGNATOR_INDEX(triangle->edge_designators[edge_index_index]));

		for (long designator_index = 0; designator_index < edge->adjacent_triangle_designators.count; designator_index++)
		{
			long neighbor_triangle_index = EDGE_TRIANGLE_DESIGNATOR_INDEX(edge->adjacent_triangle_designators.element(designator_index));
			connected_triangle const *neighbor_triangle = geometry->triangles.get_element(neighbor_triangle_index);
			bool neighbor_portal = geometry->materials.get_element(neighbor_triangle->material_index)->type == _connected_material_type_portal;

			if (TRIANGLE_PLANE_DESIGNATOR_INDEX(neighbor_triangle->plane_designator) == plane_index
				&& neighbor_portal == portal
				&& !triangle_touched_bitvector->bit_vector_test_flag(neighbor_triangle_index))
			{
				split_find_plane_segment_recursive(plane_index, neighbor_triangle_index, original_plane, maximum_original_error, plane, maximum_error, triangle_touched_bitvector);
			}
		}
	}
}

/* the ones that were correct at first, then portals, then the ones with the smallest error */
bool connected_plane_builder::sort_incorrect_planes(long index0, long index1, void const *data)
{
	array_template<planar_geometry> const *planes = (array_template<planar_geometry> const *)data;
	planar_geometry const *plane0 = planes->get_element(index0);
	planar_geometry const *plane1 = planes->get_element(index1);
	bool only_portal0;
	bool only_portal1;
	real average_error0;
	real average_error1;

	if (plane0->originally_correct && !plane1->originally_correct)
	{
		return true;
	}

	if (!plane0->originally_correct && plane1->originally_correct)
	{
		return false;
	}

	only_portal0 = plane0->contains_portal && !plane0->contains_nonportal;
	only_portal1 = plane1->contains_portal && !plane1->contains_nonportal;

	if (only_portal0 && !only_portal1)
	{
		return true;
	}

	if (!only_portal0 && only_portal1)
	{
		return false;
	}

	match_assert(THIS_FILE, 5641, plane0->point_designators.count > 0);
	match_assert(THIS_FILE, 5642, plane1->point_designators.count > 0);

	average_error0 = plane0->total_point_error / plane0->point_designators.count;
	average_error1 = plane0->total_point_error / plane0->point_designators.count;

	return MAX(average_error0, plane0->maximum_error) < MAX(average_error1, plane1->maximum_error);
}

void connected_plane_builder::copy_planes_and_positions() const
{
	progress_new("copying planes");
	geometry->planes.resize(planes.count);

	for (long plane_index = 0; plane_index < planes.count; plane_index++)
	{
		planar_geometry const *plane = planes.get_element(plane_index);
		connected_plane *connected_plane = geometry->planes.get_element(plane_index);

		progress_update(plane_index, planes.count);
		connected_plane->plane = plane->plane;
	}

	progress_done();

	progress_new("copying points");

	for (long point_index = 0; point_index < geometry->points.count; point_index++)
	{
		connected_point *point = geometry->points.get_element(point_index);

		progress_update(point_index, geometry->points.count);
		point->position = moved_points.get_element(point_index)->position;
	}

	progress_done();
}

real connected_plane_builder::plane_point_tolerance(real_plane3d const *plane) const
{
	return MAX(_plane_point_tolerance, fabs(plane->d) * REAL_PRECISION);
}

void connected_plane_builder::build_triangle_plane(long triangle_index, bool use_moved_points, real_plane3d *plane)
{
	connected_triangle const *triangle = geometry->triangles.get_element(triangle_index);
	real_point3d const *positions[k_vertices_per_triangle_count];
	real_vector3d const *normals[k_vertices_per_triangle_count];

	for (long vertex_index_index = 0; vertex_index_index < k_vertices_per_triangle_count; vertex_index_index++)
	{
		connected_vertex const *vertex = geometry->vertices.get_element(triangle->vertex_indices[vertex_index_index]);

		normals[vertex_index_index] = &vertex->normal;

		if (use_moved_points)
		{
			positions[vertex_index_index] = &moved_points.get_element(vertex->point_index)->position;
		}
		else
		{
			positions[vertex_index_index] = &geometry->points.get_element(vertex->point_index)->position;
		}
	}

	if (!plane3d_from_points_precise(plane, positions[0], positions[1], positions[2]))
	{
		plane3d_from_points_robust(plane, positions[0], positions[1], positions[2], normals[0], normals[1], normals[2]);
	}
}

bool connected_plane_builder::plane3d_from_points_precise(real_plane3d *plane, real_point3d const *point0, real_point3d const *point1, real_point3d const *point2)
{
	bool success = false;
	double_vector3d a;
	double_vector3d b;
	double_vector3d normal;
	double magnitude;

	a.i = point1->x - point0->x;
	a.j = point1->y - point0->y;
	a.k = point1->z - point0->z;
	b.i = point2->x - point0->x;
	b.j = point2->y - point0->y;
	b.k = point2->z - point0->z;

	normal.i = a.j * b.k - a.k * b.j;
	normal.j = a.k * b.i - a.i * b.k;
	normal.k = a.i * b.j - a.j * b.i;

	magnitude = sqrt(normal.i * normal.i + normal.j * normal.j + normal.k * normal.k);

	if (magnitude > _plane_normal_precise_epsilon)
	{
		double scale = 1.0 / magnitude;
		double d;

		normal.i *= scale;
		normal.j *= scale;
		normal.k *= scale;
		d = point0->x * normal.i + point0->y * normal.j + point0->z * normal.k;

		plane->n.i = normal.i;
		plane->n.j = normal.j;
		plane->n.k = normal.k;
		plane->d = d;

		success = true;
	}

	return success;
}

/* always finds a plane: for points on a line, one that contains the line and looks where the normals do */
void connected_plane_builder::plane3d_from_points_robust(real_plane3d *plane, real_point3d const *point0, real_point3d const *point1, real_point3d const *point2, real_vector3d const *normal0, real_vector3d const *normal1, real_vector3d const *normal2)
{
	real_vector3d normal;
	real_vector3d a;
	real_vector3d b;
	real d0;
	real d1;
	real d2;
	real d;

	vector_from_points3d(point0, point1, &a);
	vector_from_points3d(point0, point2, &b);
	cross_product3d(&a, &b, &normal);

	if (normalize3d(&normal) <= _plane_normal_robust_epsilon)
	{
		vector_from_points3d(point1, point2, &a);
		vector_from_points3d(point1, point0, &b);
		cross_product3d(&a, &b, &normal);

		if (normalize3d(&normal) <= _plane_normal_robust_epsilon)
		{
			vector_from_points3d(point2, point0, &a);
			vector_from_points3d(point2, point1, &b);
			cross_product3d(&a, &b, &normal);

			if (normalize3d(&normal) <= _plane_normal_robust_epsilon)
			{
				real_vector3d edge01;
				real_vector3d edge12;
				real_vector3d edge20;
				real_vector3d longest_edge;
				real length01;
				real length12;
				real length20;
				bool success = false;

				vector_from_points3d(point0, point1, &edge01);
				vector_from_points3d(point1, point2, &edge12);
				vector_from_points3d(point2, point0, &edge20);
				length01 = magnitude_squared3d(&edge01);
				length12 = magnitude_squared3d(&edge12);
				length20 = magnitude_squared3d(&edge20);

				longest_edge = length12 > length20 ? (length01 > length12 ? edge01 : edge12) : (length01 > length20 ? edge01 : edge20);

				if (normalize3d(&longest_edge) > _plane_normal_robust_epsilon)
				{
					real_vector3d average_normal;

					add_vectors3d(normal0, normal1, &average_normal);
					add_vectors3d(&average_normal, normal2, &average_normal);

					if (normalize3d(&average_normal) > _plane_normal_robust_epsilon)
					{
						real_vector3d perpendicular;

						cross_product3d(&longest_edge, &average_normal, &perpendicular);
						cross_product3d(&perpendicular, &longest_edge, &normal);
						success = normalize3d(&normal) > _plane_normal_robust_epsilon;
					}

					if (!success)
					{
						real_vector3d perpendicular;

						cross_product3d(&longest_edge, global_up3d, &perpendicular);
						cross_product3d(&perpendicular, global_up3d, &normal);
						success = normalize3d(&normal) > _plane_normal_robust_epsilon;
					}
				}

				if (!success)
				{
					normal = *global_up3d;
				}
			}
		}
	}

	d0 = dot_product3d((real_vector3d const *)point0, &normal);
	d1 = dot_product3d((real_vector3d const *)point1, &normal);
	d2 = dot_product3d((real_vector3d const *)point2, &normal);
	d = (d0 + d1 + d2) / 3.0f;

	match_assert(THIS_FILE, 6318, fabs(d0 - d) < MAX(_plane_point_tolerance, d * REAL_PRECISION));
	match_assert(THIS_FILE, 6319, fabs(d1 - d) < _plane_point_tolerance);
	match_assert(THIS_FILE, 6320, fabs(d2 - d) < _plane_point_tolerance);

	plane->n = normal;
	plane->d = d;
}

// part 2
