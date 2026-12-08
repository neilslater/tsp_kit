// ext/tsp_kit/struct_distance_rank.c

#include "struct_distance_rank.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Definitions for DistanceRank memory management
//

DistanceRank *distance_rank__create() {
  DistanceRank *distance_rank;
  distance_rank = xmalloc( sizeof(DistanceRank) );
  distance_rank->num_nodes = 0;
  distance_rank->max_rank = 0;
  distance_rank->closest_nodes_shape = NULL;
  distance_rank->narr_closest_nodes = Qnil;
  distance_rank->closest_nodes = NULL;
  return distance_rank;
}

void distance_rank__init( DistanceRank *distance_rank, int num_nodes, int max_rank ) {
  size_t i;
  int32_t *narr_closest_nodes_ptr;

  tsp_checked_count((size_t)num_nodes, (size_t)max_rank, sizeof(int32_t));
  distance_rank->num_nodes = num_nodes;

  distance_rank->max_rank = max_rank;

  distance_rank->closest_nodes_shape = ALLOC_N( int, 2 );
  distance_rank->closest_nodes_shape[0] = num_nodes;
  distance_rank->closest_nodes_shape[1] = max_rank;
  distance_rank->narr_closest_nodes = tsp_numo_new(numo_cInt32, 2, distance_rank->closest_nodes_shape);
  narr_closest_nodes_ptr = (int32_t *)tsp_numo_write_pointer(distance_rank->narr_closest_nodes);
  for( i = 0; i < (size_t)num_nodes * max_rank; i++ ) {
    narr_closest_nodes_ptr[i] = -1;
  }
  distance_rank->closest_nodes = narr_closest_nodes_ptr;

  return;
}

void distance_rank__destroy( DistanceRank *distance_rank ) {
  xfree( distance_rank->closest_nodes_shape );
  xfree( distance_rank );
  return;
}

void distance_rank__gc_mark( DistanceRank *distance_rank ) {
  rb_gc_mark_movable(distance_rank->narr_closest_nodes);
  return;
}

void distance_rank__gc_compact(DistanceRank *distance_rank) {
  distance_rank->narr_closest_nodes = rb_gc_location(distance_rank->narr_closest_nodes);
  return;
}

void distance_rank__refresh(DistanceRank *value) {
  value->closest_nodes = (int32_t *)tsp_numo_checked_pointer(
    value->narr_closest_nodes, value->num_nodes, value->max_rank, 0);
}

size_t distance_rank__memsize(const void *address) {
  const DistanceRank *value = address;
  return value ? sizeof(*value) + (value->closest_nodes_shape ? 2 * sizeof(int) : 0) : 0;
}

void distance_rank__deep_copy(DistanceRank *copy, DistanceRank *original) {
  distance_rank__refresh(original);
  distance_rank__init(copy, original->num_nodes, original->max_rank);
  rb_funcall(copy->narr_closest_nodes, rb_intern("store"), 1, original->narr_closest_nodes);
  distance_rank__refresh(copy);
}

////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct {
  DistanceRank *rank;
  void *nodes;
  DISTANCEARRAYFN distances_from;
  int *ids;
  double *distances;
} RankBuild;

static VALUE rank_build_cleanup(VALUE context) {
  RankBuild *build = (RankBuild *)context;
  xfree(build->ids);
  xfree(build->distances);
  return Qnil;
}

static VALUE rank_build_rows(VALUE context) {
  RankBuild *build = (RankBuild *)context;
  DistanceRank *dr = build->rank;
  int n = dr->num_nodes;
  build->ids = ALLOC_N(int, n);
  build->distances = ALLOC_N(double, n);
  for (int j = 0; j < n; j++) build->ids[j] = j;
  for (int i = 0; i < n; i++) {
    build->distances_from(build->nodes, i, build->distances);
    quicksort_ids_by_double(build->ids, build->distances, 0, n - 1);
    int selected = 0;
    for (int j = 0; j < n && selected < dr->max_rank; j++) {
      if (build->ids[j] != i) dr->closest_nodes[(size_t)i * dr->max_rank + selected++] = build->ids[j];
    }
  }
  return Qnil;
}

void distance_rank__fill(DistanceRank *rank, void *nodes, int n, int max_rank, DISTANCEARRAYFN distances_from) {
  distance_rank__init(rank, n, max_rank);
  RankBuild build = { rank, nodes, distances_from, NULL, NULL };
  rb_ensure(rank_build_rows, (VALUE)&build, rank_build_cleanup, (VALUE)&build);
}

void distance_rank__resize( DistanceRank *distance_rank, int new_max_rank ) {
  int i, j, nn, copy_size;
  int *new_cn_ptr;
  VALUE new_cn;

  nn = distance_rank->num_nodes;
  int shape[2] = { nn, new_max_rank };
  tsp_checked_count((size_t)nn, (size_t)new_max_rank, sizeof(int32_t));
  new_cn = tsp_numo_new(numo_cInt32, 2, shape);
  new_cn_ptr = (int32_t *)tsp_numo_write_pointer(new_cn);

  copy_size = new_max_rank;
  if (new_max_rank > distance_rank->max_rank) {
    copy_size = distance_rank->max_rank;
  }

  for( i = 0; i < nn; i++ ) {
    memcpy( (new_cn_ptr + (size_t)i * new_max_rank), (distance_rank->closest_nodes + (size_t)i * distance_rank->max_rank), copy_size * sizeof(int32_t) );
  }

  // We *could* recalculate distances here, but user can always do that. Instead we add empty space.
  if (new_max_rank > distance_rank->max_rank) {
    for( i = 0; i < nn; i++ ) {
      for( j = copy_size; j < new_max_rank; j++ ) {
        new_cn_ptr[(size_t)i * new_max_rank + j] = -1;
      }
    }
  }

  distance_rank->closest_nodes_shape[1] = new_max_rank;
  distance_rank->max_rank = new_max_rank;
  distance_rank->narr_closest_nodes = new_cn;
  distance_rank->closest_nodes = new_cn_ptr;

  return;
}

/* Keep the original prefixes immutable while counting and constructing their union. */
typedef struct {
  DistanceRank *source;
  DistanceRank *destination;
  void *nodes;
  DISTANCEFN distance;
  int cutoff;
  int *counts;
  int *seen;
  double *costs;
} ReciprocalBuild;

static int prefix_size(ReciprocalBuild *build, int row) {
  int limit = build->cutoff < build->source->max_rank ? build->cutoff : build->source->max_rank;
  int *ids = build->source->closest_nodes + (size_t)row * build->source->max_rank;
  int length = 0;
  while (length < limit && ids[length] >= 0) length++;
  return length;
}

static bool prefix_contains(ReciprocalBuild *build, int row, int id) {
  int *ids = build->source->closest_nodes + (size_t)row * build->source->max_rank;
  int length = prefix_size(build, row);
  for (int j = 0; j < length; j++) if (ids[j] == id) return true;
  return false;
}

static VALUE reciprocal_cleanup(VALUE context) {
  ReciprocalBuild *build = (ReciprocalBuild *)context;
  xfree(build->counts);
  xfree(build->seen);
  xfree(build->costs);
  return Qnil;
}

static void validate_rank_rows(ReciprocalBuild *build) {
  DistanceRank *source = build->source;
  int n = source->num_nodes;
  build->seen = ALLOC_N(int, n);
  for (int i = 0; i < n; i++) build->seen[i] = -1;
  for (int i = 0; i < n; i++) {
    bool padding = false;
    for (int j = 0; j < source->max_rank; j++) {
      int id = source->closest_nodes[(size_t)i * source->max_rank + j];
      if (id == -1) { padding = true; continue; }
      if (id < 0 || id >= n || id == i || padding || build->seen[id] == i)
        rb_raise(rb_eArgError, "Rank rows require distinct non-self IDs and trailing -1 padding");
      build->seen[id] = i;
    }
  }
}

static VALUE reciprocal_build(VALUE context) {
  ReciprocalBuild *build = (ReciprocalBuild *)context;
  DistanceRank *source = build->source, *destination = build->destination;
  int n = source->num_nodes;
  validate_rank_rows(build);
  build->counts = ALLOC_N(int, n);
  for (int i = 0; i < n; i++) build->counts[i] = prefix_size(build, i);
  for (int i = 0; i < n; i++) {
    int length = prefix_size(build, i);
    for (int j = 0; j < length; j++) {
      int id = source->closest_nodes[(size_t)i * source->max_rank + j];
      if (!prefix_contains(build, id, i)) build->counts[id]++;
    }
  }
  int width = build->cutoff;
  for (int i = 0; i < n; i++) if (build->counts[i] > width) width = build->counts[i];
  distance_rank__init(destination, n, width);
  for (int i = 0; i < n; i++) {
    int length = prefix_size(build, i);
    memcpy(destination->closest_nodes + (size_t)i * width,
           source->closest_nodes + (size_t)i * source->max_rank, length * sizeof(int));
    build->counts[i] = length;
  }
  for (int i = 0; i < n; i++) {
    int length = prefix_size(build, i);
    for (int j = 0; j < length; j++) {
      int id = source->closest_nodes[(size_t)i * source->max_rank + j];
      if (!prefix_contains(build, id, i)) destination->closest_nodes[(size_t)id * width + build->counts[id]++] = i;
    }
  }
  build->costs = ALLOC_N(double, n);
  for (int i = 0; i < n; i++) {
    int *ids = destination->closest_nodes + (size_t)i * width;
    for (int j = 0; j < build->counts[i]; j++) build->costs[ids[j]] = build->distance(build->nodes, i, ids[j]);
    quicksort_ids_by_double(ids, build->costs, 0, build->counts[i] - 1);
  }
  return Qnil;
}

void distance_rank__complete(DistanceRank *destination, DistanceRank *source, void *nodes,
                             DISTANCEFN distance, int cutoff) {
  ReciprocalBuild build = { source, destination, nodes, distance, cutoff, NULL, NULL, NULL };
  rb_ensure(reciprocal_build, (VALUE)&build, reciprocal_cleanup, (VALUE)&build);
}
