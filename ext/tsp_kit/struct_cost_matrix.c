// ext/tsp_kit/struct_cost_matrix.c

#include "struct_cost_matrix.h"

//////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Definitions for CostMatrix memory management
//

CostMatrix *cost_matrix__create() {
  CostMatrix *cost_matrix;
  cost_matrix = xmalloc( sizeof(CostMatrix) );
  cost_matrix->num_nodes = 0;
  cost_matrix->weights_shape = NULL;
  cost_matrix->narr_weights = Qnil;
  cost_matrix->weights = NULL;
  return cost_matrix;
}

void cost_matrix__init( CostMatrix *cost_matrix, int num_nodes ) {
  size_t i;
  double *narr_weights_ptr;

  tsp_checked_count((size_t)num_nodes, (size_t)num_nodes, sizeof(double));
  cost_matrix->num_nodes = num_nodes;

  cost_matrix->weights_shape = ALLOC_N( int, 2 );
  cost_matrix->weights_shape[0] = num_nodes;
  cost_matrix->weights_shape[1] = num_nodes;
  cost_matrix->narr_weights = tsp_numo_new(numo_cDFloat, 2, cost_matrix->weights_shape);
  narr_weights_ptr = (double *)tsp_numo_write_pointer(cost_matrix->narr_weights);
  for( i = 0; i < (size_t)num_nodes * num_nodes; i++ ) {
    narr_weights_ptr[i] = 0.0;
  }
  cost_matrix->weights = narr_weights_ptr;

  return;
}

void cost_matrix__destroy( CostMatrix *cost_matrix ) {
  xfree( cost_matrix->weights_shape );
  xfree( cost_matrix );
  return;
}

void cost_matrix__gc_mark( CostMatrix *cost_matrix ) {
  rb_gc_mark_movable(cost_matrix->narr_weights);
  return;
}

void cost_matrix__gc_compact(CostMatrix *cost_matrix) {
  cost_matrix->narr_weights = rb_gc_location(cost_matrix->narr_weights);
  return;
}

void cost_matrix__refresh(CostMatrix *value) {
  value->weights = (double *)tsp_numo_checked_pointer(
    value->narr_weights, value->num_nodes, value->num_nodes, 0);
}

size_t cost_matrix__memsize(const void *address) {
  const CostMatrix *value = address;
  return value ? sizeof(*value) + (value->weights_shape ? 2 * sizeof(int) : 0) : 0;
}

void cost_matrix__deep_copy(CostMatrix *copy, CostMatrix *original) {
  cost_matrix__refresh(original);
  cost_matrix__init(copy, original->num_nodes);
  rb_funcall(copy->narr_weights, rb_intern("store"), 1, original->narr_weights);
  cost_matrix__refresh(copy);
}

////////////////////////////////////////////////////////////////////////////////////////////////////

bool cost_matrix__validate(CostMatrix *matrix) {
  int n = matrix->num_nodes;
  double *weights = matrix->weights;
  for (int i = 0; i < n; i++) {
    if (weights[(size_t)i * n + i] != 0.0) return false;
    for (int j = i + 1; j < n; j++) {
      double value = weights[(size_t)i * n + j];
      if (!isfinite(value) || value < 0.0 || value != weights[(size_t)j * n + i]) return false;
    }
  }
  return true;
}

void cost_matrix__assert_valid(CostMatrix *matrix) {
  if (!cost_matrix__validate(matrix)) rb_raise(rb_eArgError, "Weights must be finite, nonnegative, symmetric with zero diagonal");
}

double cost_matrix__distance_between(void *address, int a, int b) {
  CostMatrix *matrix = address;
  int n = matrix->num_nodes;
  double value = matrix->weights[(size_t)a * n + b];
  if (!isfinite(value) || value < 0.0 || value != matrix->weights[(size_t)b * n + a] ||
      matrix->weights[(size_t)a * n + a] != 0.0 || matrix->weights[(size_t)b * n + b] != 0.0)
    rb_raise(rb_eArgError, "Weights must be finite, nonnegative, symmetric with zero diagonal");
  return value;
}

void cost_matrix__all_distances_from(void *address, int node_id, double *buffer) {
  CostMatrix *matrix = address;
  for (int j = 0; j < matrix->num_nodes; j++) buffer[j] = cost_matrix__distance_between(matrix, node_id, j);
}
