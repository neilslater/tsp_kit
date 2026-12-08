// ext/tsp_kit/struct_euclidean_nodes.c

#include "struct_euclidean_nodes.h"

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

// This takes void* first argument to fit with DISTANCEFN definition
double euclidean_nodes__distance_between( void *nodes_addr, int node_a_id, int node_b_id ) {
  EuclideanNodes *nodes = (EuclideanNodes *) nodes_addr;
  int numd = nodes->num_dims;

  double d2 = 0.0;
  for( int i = 0; i < numd; i++ ) {
    double dx = nodes->locations[i+(size_t)numd*node_a_id] - nodes->locations[i+(size_t)numd*node_b_id];
    d2 += dx * dx;
  }

  return sqrt(d2);
}

void euclidean_nodes__all_distances_from( void *nodes_addr, int node_id, double *distances_buffer ) {
  EuclideanNodes *nodes = (EuclideanNodes *) nodes_addr;
  int numn = nodes->num_nodes;
  int numd = nodes->num_dims;
  double *loc = nodes->locations;
  size_t node_a_offset = (size_t)numd * node_id;

  for( int j = 0; j < numn; j++ ) {
    double d2 = 0.0;
    size_t node_b_offset = (size_t)numd * j;
    for( int i = 0; i < numd; i++ ) {
      double dx = loc[i + node_a_offset] - loc[i + node_b_offset];
      d2 += dx * dx;
    }
    distances_buffer[j] = sqrt(d2);
  }

  return;
}

void euclidean_nodes__fill_cost_matrix( EuclideanNodes *nodes, CostMatrix *cm ) {
  double *w;
  int numn = nodes->num_nodes;
  int numd = nodes->num_dims;
  double *loc = nodes->locations;

  cost_matrix__init( cm, nodes->num_nodes );
  w = cm->weights;

  for( int i = 0; i < (numn-1); i++ ) {
    size_t node_i_offset = (size_t)numd * i;
    for( int j = i+1; j < numn; j++ ) {
      size_t node_j_offset = (size_t)numd * j;
      double d2 = 0.0;
      for( int d = 0; d < numd; d++ ) {
        double dx = loc[d + node_i_offset] - loc[d + node_j_offset];
        d2 += dx * dx;
      }
      d2 = sqrt(d2);
      w[(size_t)j * numn + i] = d2;
      w[(size_t)i * numn + j] = d2;
    }
  }

  return;
}
