// ext/tsp_kit/struct_euclidean_nodes.c

#include "struct_euclidean_nodes.h"
#include <float.h>

//////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Definitions for EuclideanNodes memory management
//

EuclideanNodes *euclidean_nodes__create() {
  EuclideanNodes *nodes;
  nodes = xmalloc( sizeof(EuclideanNodes) );
  nodes->num_nodes = 0;
  nodes->num_dims = 0;
  nodes->locations_shape = NULL;
  nodes->narr_locations = Qnil;
  nodes->locations = NULL;
  return nodes;
}

void euclidean_nodes__init( EuclideanNodes *nodes, int num_nodes, int num_dims ) {
  size_t i;
  double *narr_locations_ptr;

  tsp_checked_count((size_t)num_nodes, (size_t)num_dims, sizeof(double));
  nodes->num_nodes = num_nodes;
  nodes->num_dims = num_dims;

  nodes->locations_shape = ALLOC_N( int, 2 );
  nodes->locations_shape[0] = num_nodes;
  nodes->locations_shape[1] = num_dims;
  nodes->narr_locations = tsp_numo_new(numo_cDFloat, 2, nodes->locations_shape);
  narr_locations_ptr = (double *)tsp_numo_write_pointer(nodes->narr_locations);
  for( i = 0; i < (size_t)num_nodes * num_dims; i++ ) {
    narr_locations_ptr[i] = 0.0;
  }
  nodes->locations = narr_locations_ptr;

  return;
}

void euclidean_nodes__destroy( EuclideanNodes *nodes ) {
  xfree( nodes->locations_shape );
  xfree( nodes );
  return;
}

void euclidean_nodes__gc_mark( EuclideanNodes *nodes ) {
  rb_gc_mark_movable(nodes->narr_locations);
  return;
}

void euclidean_nodes__gc_compact(EuclideanNodes *nodes) {
  nodes->narr_locations = rb_gc_location(nodes->narr_locations);
  return;
}

void euclidean_nodes__refresh(EuclideanNodes *value) {
  value->locations = (double *)tsp_numo_checked_pointer(
    value->narr_locations, value->num_nodes, value->num_dims, 0);
}

size_t euclidean_nodes__memsize(const void *address) {
  const EuclideanNodes *value = address;
  return value ? sizeof(*value) + (value->locations_shape ? 2 * sizeof(int) : 0) : 0;
}

void euclidean_nodes__deep_copy(EuclideanNodes *copy, EuclideanNodes *original) {
  euclidean_nodes__refresh(original);
  euclidean_nodes__init(copy, original->num_nodes, original->num_dims);
  rb_funcall(copy->narr_locations, rb_intern("store"), 1, original->narr_locations);
  euclidean_nodes__refresh(copy);
}

///////////////////////////////////////////////////////////////////////////////////////////////////
//
// User functions
//

void euclidean_nodes__validate(EuclideanNodes *nodes) {
  size_t count = (size_t)nodes->num_nodes * nodes->num_dims;
  for (size_t i = 0; i < count; i++) {
    if (!isfinite(nodes->locations[i])) rb_raise(rb_eArgError, "Coordinates must be finite");
  }
}

/* Stable fallback for squared sums outside the normal floating-point range. */
static double scaled_norm(const double *delta, int dims) {
  double scale = 0.0, sum = 1.0;
  for (int i = 0; i < dims; i++) {
    double value = fabs(delta[i]);
    if (!isfinite(value)) rb_raise(rb_eRangeError, "Euclidean distance exceeds finite double range");
    if (value == 0.0) continue;
    if (scale < value) {
      double ratio = scale / value;
      sum = 1.0 + sum * ratio * ratio;
      scale = value;
    } else {
      double ratio = value / scale;
      sum += ratio * ratio;
    }
  }
  double result = scale * sqrt(sum);
  if (!isfinite(result)) rb_raise(rb_eRangeError, "Euclidean distance exceeds finite double range");
  return result;
}

static double euclidean_distance(EuclideanNodes *nodes, int a, int b, bool validated) {
  int dims = nodes->num_dims;
  double delta[10], squares = 0.0;
  for (int i = 0; i < dims; i++) {
    double left = nodes->locations[(size_t)a * dims + i];
    double right = nodes->locations[(size_t)b * dims + i];
    if (!validated && (!isfinite(left) || !isfinite(right))) rb_raise(rb_eArgError, "Coordinates must be finite");
    delta[i] = left - right;
    squares += delta[i] * delta[i];
  }
  /* The normal-range fast path retains ordinary accuracy and avoids divisions.
     Overflowed or subnormal sums are recomputed using a scaled norm. */
  if (isfinite(squares) && squares >= DBL_MIN) return sqrt(squares);
  return scaled_norm(delta, dims);
}

double euclidean_nodes__distance_between(void *address, int a, int b) {
  return euclidean_distance(address, a, b, false);
}

/* Bulk callers validate coordinates once at their public stage boundary. */
void euclidean_nodes__all_distances_from(void *address, int node_id, double *buffer) {
  EuclideanNodes *nodes = address;
  for (int i = 0; i < nodes->num_nodes; i++) buffer[i] = euclidean_distance(nodes, node_id, i, true);
}

void euclidean_nodes__fill_cost_matrix(EuclideanNodes *nodes, CostMatrix *matrix) {
  cost_matrix__init(matrix, nodes->num_nodes);
  int n = nodes->num_nodes;
  for (int i = 0; i < n; i++) {
    for (int j = i + 1; j < n; j++) {
      double distance = euclidean_distance(nodes, i, j, true);
      matrix->weights[(size_t)i * n + j] = distance;
      matrix->weights[(size_t)j * n + i] = distance;
    }
  }
}
