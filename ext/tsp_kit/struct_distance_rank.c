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
    memcpy(dr->closest_nodes + (size_t)i * dr->max_rank, build->ids + 1, dr->max_rank * sizeof(int));
    for (int j = dr->max_rank; j > 0; j--) {
      if (build->distances[build->ids[j]] > 1.0e300) dr->closest_nodes[j - 1] = -1;
      else break;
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

// This is called in a loop by another method that ensures we have enough size
int distance_rank__reciprocate( DistanceRank *distance_rank, void * nodes, DISTANCEFN dfunc, int rank_cutoff, int max_ranks_buffer ) {
  int i, j, n, m, p, q;
  bool found;
  int *k;
  int *matrix;
  int max_max_rank = rank_cutoff;
  double * distances;

  // Resize to buffer
  distance_rank__resize( distance_rank, max_ranks_buffer );

  n = distance_rank->num_nodes;
  m = distance_rank->max_rank;
  matrix = distance_rank->closest_nodes;
  distances = ALLOC_N( double, n );

  // Clear out any "extras"
  for(i = 0; i < n; i++) {
    for(j = rank_cutoff; j < m; j++) {
      matrix[(size_t)i*m + j] = -1;
    }
  }

  k = ALLOC_N( int, n );
  for(i = 0; i < n; i++) {
    for(j = 0; j < rank_cutoff; j++) {
      if (matrix[(size_t)i*m + j] < 0 ) break;
    }
    k[i] = j; // This is first -1 entry for node i, which may be less than the reciprocate limit
  }

  for(i = 0; i < n; i++) {
    for(j = 0; j < k[i]; j++) {
      // i mentions p . . .
      p = matrix[(size_t)i*m + j];

      // Does p mention i back?
      found = false;
      for(q = 0; q < m; q++) {
        if (matrix[(size_t)p*m + q] == i) {
          found = true;
          break;
        }
      }
      if (! found) {
        // No, so add to p's list
        if (k[p] < m) {
          matrix[(size_t)p*m + k[p]] = i;
        }
        k[p]++;
        if (k[p] > max_max_rank) {
          max_max_rank = k[p];
        }
      }
    }

    // TODO: Some kind of callback in order to display progress?
  }

  // Sort each row in distance order
  for(i = 0; i < n; i++) {
    for(j = 0; j < k[i]; j++) {
      p = matrix[(size_t)i*m + j];
      distances[p] = (*dfunc)( nodes, i, p );
    }
    // Got to be careful not to extend sort into next row, as we may have over-run
    quicksort_ids_by_double( (matrix + (size_t)i*m), distances, 0, (k[i] < m ? k[i] - 1 : m - 1) );
  }

  xfree(k);
  xfree(distances);

  return max_max_rank;
}

void distance_rank__bidirectional( DistanceRank *distance_rank, void * nodes, DISTANCEFN dfunc, int rank_cutoff ) {
  int max_ranks_buffer, needed_max_ranks;

  if (rank_cutoff >= distance_rank->num_nodes) {
    rank_cutoff = distance_rank->num_nodes - 1;
  }

  max_ranks_buffer = rank_cutoff * 2;
  if (max_ranks_buffer >= distance_rank->num_nodes) {
    max_ranks_buffer = distance_rank->num_nodes - 1;
  }

  needed_max_ranks = distance_rank__reciprocate( distance_rank, nodes, dfunc, rank_cutoff, max_ranks_buffer );

  // Downsize
  if (needed_max_ranks < max_ranks_buffer) {
    distance_rank__resize( distance_rank, needed_max_ranks );
  }

  // Re-do at correct larger size
  if (needed_max_ranks > max_ranks_buffer) {
    distance_rank__reciprocate( distance_rank, nodes, dfunc, rank_cutoff, needed_max_ranks );
  }

  return;
}
