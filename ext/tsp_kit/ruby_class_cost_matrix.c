// ext/tsp_kit/ruby_class_cost_matrix.c

#include "ruby_class_cost_matrix.h"
#include "ruby_class_distance_rank.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Ruby bindings for training data arrays - the deeper implementation is in
//  struct_cost_matrix.c
//

static const rb_data_type_t cost_matrix_data_type = {
  .wrap_struct_name = "TspKit::Nodes::CostMatrix",
  .function = {
    .dmark = (RUBY_DATA_FUNC)cost_matrix__gc_mark,
    .dfree = (RUBY_DATA_FUNC)cost_matrix__destroy,
    .dsize = cost_matrix__memsize,
    .dcompact = (RUBY_DATA_FUNC)cost_matrix__gc_compact
  },
  .flags = RUBY_TYPED_FREE_IMMEDIATELY
};

VALUE cost_matrix_as_ruby_class( CostMatrix *cost_matrix , VALUE klass ) {
  return TypedData_Wrap_Struct( klass, &cost_matrix_data_type, cost_matrix );
}

VALUE cost_matrix_alloc(VALUE klass) {
  return cost_matrix_as_ruby_class( cost_matrix__create(), klass );
}

CostMatrix *get_cost_matrix_struct( VALUE obj ) {
  CostMatrix *cost_matrix;
  TypedData_Get_Struct( obj, CostMatrix, &cost_matrix_data_type, cost_matrix );
  return cost_matrix;
}

void assert_value_wraps_cost_matrix( VALUE obj ) {
  if (!value_wraps_cost_matrix(obj)) {
    rb_raise( rb_eTypeError, "Expected a CostMatrix object, but got something else" );
  }
}

bool value_wraps_cost_matrix(VALUE obj) {
  return rb_typeddata_is_kind_of(obj, &cost_matrix_data_type);
}

/* Document-class: TspKit::CostMatrix
 *
 */

////////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Network method definitions
//

/* @overload initialize( num_nodes )
 * Creates a new ...
 * @param [Integer] num_nodes ...
 * @return [TspKit::CostMatrix] new ...
 */
VALUE cost_matrix_rbobject__initialize( VALUE self, VALUE rv_num_nodes ) {
  int num_nodes;
  CostMatrix *cost_matrix = get_cost_matrix_struct( self );
  rb_check_frozen(self);
  if (cost_matrix->weights_shape) rb_raise(rb_eArgError, "Object already initialized");

  num_nodes = NUM2INT( rv_num_nodes );
  if (num_nodes < 3 || num_nodes > 50000) {
    rb_raise(rb_eArgError, "num_nodes %d is outside accepted range 3..50000", num_nodes);
  }

  cost_matrix__init( cost_matrix, num_nodes );

  return self;
}

/* @overload clone
 * When cloned, the returned CostMatrix has deep copies of C data.
 * @return [TspKit::CostMatrix] new
 */
VALUE cost_matrix_rbobject__initialize_copy( VALUE copy, VALUE orig ) {
  CostMatrix *cost_matrix_copy;
  CostMatrix *cost_matrix_orig;

  if (copy == orig) return copy;
  rb_check_frozen(copy);
  cost_matrix_orig = get_cost_matrix_struct( orig );
  cost_matrix_copy = get_cost_matrix_struct( copy );

  if (cost_matrix_copy->weights_shape) rb_raise(rb_eArgError, "Object already initialized");
  cost_matrix__deep_copy( cost_matrix_copy, cost_matrix_orig );
  RB_GC_GUARD(orig);

  return copy;
}

/* @!attribute [r] num_nodes
 * Description goes here
 * @return [Integer]
 */
VALUE cost_matrix_rbobject__get_num_nodes( VALUE self ) {
  CostMatrix *cost_matrix = get_cost_matrix_struct( self );
  cost_matrix__refresh(cost_matrix);
  return INT2NUM( cost_matrix->num_nodes );
}

/* @!attribute [r] weights
 * Description goes here
 * @return [Numo::DFloat]
 */
VALUE cost_matrix_rbobject__get_narr_weights( VALUE self ) {
  CostMatrix *cost_matrix = get_cost_matrix_struct( self );
  cost_matrix__refresh(cost_matrix);
  return cost_matrix->narr_weights;
}

/* @overload from_data( weights )
 * Creates a TspKit::Nodes::CostMatrix from a two-dimensional Numo array.
 *
 * @return [TspKit::Nodes::CostMatrix] new instance
 */
VALUE cost_matrix_rbclass__from_data( VALUE self, VALUE rv_weights) {
  narray_t *narr;
  int num_nodes;
  VALUE rv_nodes;
  CostMatrix *nodes;

  rv_weights = tsp_numo_real_cast(rv_weights);
  narr = tsp_numo_metadata(rv_weights);
  if (narr->ndim != 2) {
    rb_raise(rb_eArgError, "weights array should have rank 2, but is rank %d", narr->ndim);
  }

  if (narr->shape[0] > INT_MAX || narr->shape[1] > INT_MAX)
    rb_raise(rb_eRangeError, "Array dimension exceeds native index range");

  num_nodes = (int)narr->shape[0];
  if ((size_t)num_nodes != narr->shape[1]) {
    rb_raise(rb_eArgError, "weights array is not square" );
  }

  if (num_nodes < 3 || num_nodes > 50000) {
    rb_raise(rb_eArgError, "num_nodes %d is outside accepted range 3..50000", num_nodes);
  }

  tsp_checked_count((size_t)num_nodes, (size_t)num_nodes, sizeof(double));
  rv_weights = tsp_numo_owned_copy(rv_weights);
  rv_nodes = cost_matrix_alloc( self );
  nodes = get_cost_matrix_struct( rv_nodes );
  nodes->num_nodes = num_nodes;
  nodes->narr_weights = rv_weights;
  nodes->weights = (double *)tsp_numo_read_write_pointer(rv_weights);
  nodes->weights_shape = ALLOC_N( int, 2 );
  nodes->weights_shape[0] = num_nodes;
  nodes->weights_shape[1] = num_nodes;

  if ( ! cost_matrix__validate( nodes ) ) {
    rb_raise( rb_eArgError, "weights array is not valid" );
  }

  RB_GC_GUARD(rv_weights);
  return rv_nodes;
}

////////////////////////////////////////////////////////////////////////////////////////////////////

/* @overload validate( )
 * Returns true if TspKit::Nodes::CostMatrix object has valid distances
 *
 * @return [Boolean]
 */
VALUE cost_matrix_rbobject__validate( VALUE self ) {
  CostMatrix *cost_matrix = get_cost_matrix_struct( self );
  cost_matrix__refresh(cost_matrix);
  if ( cost_matrix__validate( cost_matrix ) ) {
    return Qtrue;
  }
  return Qfalse;
}

/* @overload distance_between( node_a_id, node_b_id )
 * Returns distance metric between two nodes.
 * @param [Integer] node_a_id first node
 * @param [Integer] node_b_id second node
 * @return [Float] distance between identified nodes
 */
VALUE cost_matrix_rbobject__distance_between( VALUE self, VALUE rv_node_a_id, VALUE rv_node_b_id ) {
  int node_a_id, node_b_id;
  CostMatrix *cost_matrix = get_cost_matrix_struct( self );
  cost_matrix__refresh(cost_matrix);

  node_a_id = NUM2INT( rv_node_a_id );
  if (node_a_id < 0 || node_a_id >= cost_matrix->num_nodes) {
    rb_raise(rb_eArgError, "node_a_id %d is outside accepted range 0..%d", node_a_id, cost_matrix->num_nodes-1);
  }

  node_b_id = NUM2INT( rv_node_b_id );
  if (node_b_id < 0 || node_b_id >= cost_matrix->num_nodes) {
    rb_raise(rb_eArgError, "node_b_id %d is outside accepted range 0..%d", node_b_id, cost_matrix->num_nodes-1);
  }

  return DBL2NUM( cost_matrix__distance_between( cost_matrix, node_a_id, node_b_id ) );
}

/* @overload all_distances_from( node_id )
 * Returns distance metric from one node to all other nodes.
 * @param [Integer] node_id node to measure from
 * @return [Numo::DFloat] all distances from given node
 */
VALUE cost_matrix_rbobject__all_distances_from( VALUE self, VALUE rv_node_id ) {
  int node_id;
  VALUE rv_result;
  int shape[1] = { 0 };
  CostMatrix *cost_matrix = get_cost_matrix_struct( self );
  cost_matrix__refresh(cost_matrix);

  node_id = NUM2INT( rv_node_id );
  if (node_id < 0 || node_id >= cost_matrix->num_nodes) {
    rb_raise(rb_eArgError, "node_id %d is outside accepted range 0..%d", node_id, cost_matrix->num_nodes-1);
  }

  shape[0] = cost_matrix->num_nodes;
  rv_result = tsp_numo_new(numo_cDFloat, 1, shape);
  cost_matrix__all_distances_from(
    cost_matrix, node_id, (double *)tsp_numo_write_pointer(rv_result)
  );
  return rv_result;
}

/* @overload to_distance_rank( max_rank )
 * Creates a new DistanceRank from the distances
 * @param [Integer] max_rank maximum distance rank distance to consider
 * @return [TspKit::DistanceRank] distance rank summary
 */
VALUE cost_matrix_rbobject__to_distance_rank( VALUE self, VALUE rv_max_rank ) {
  int max_rank;
  VALUE rv_dr;
  DistanceRank *dr;
  CostMatrix *cost_matrix = get_cost_matrix_struct( self );
  cost_matrix__refresh(cost_matrix);
  cost_matrix__assert_valid(cost_matrix);

  max_rank = NUM2INT(rv_max_rank);
  if ( max_rank < 2 || max_rank > (cost_matrix->num_nodes - 1) ) {
    rb_raise(rb_eArgError, "max_rank %d is out of bounds 2..%d", max_rank, (cost_matrix->num_nodes - 1));
  }

  rv_dr = distance_rank_alloc(TspKit_DistanceRank);
  dr = get_distance_rank_struct(rv_dr);
  distance_rank__fill(dr, cost_matrix, cost_matrix->num_nodes, max_rank, cost_matrix__all_distances_from);
  RB_GC_GUARD(self);

  return rv_dr;
}


////////////////////////////////////////////////////////////////////////////////////////////////////

void init_cost_matrix_class( ) {
  // CostMatrix instantiation and class methods
  rb_define_alloc_func( TspKit_CostMatrix, cost_matrix_alloc );
  rb_define_method( TspKit_CostMatrix, "initialize", cost_matrix_rbobject__initialize, 1 );
  rb_define_method( TspKit_CostMatrix, "initialize_copy", cost_matrix_rbobject__initialize_copy, 1 );
  rb_define_singleton_method( TspKit_CostMatrix, "from_data", cost_matrix_rbclass__from_data, 1 );

  // CostMatrix attributes
  rb_define_method( TspKit_CostMatrix, "num_nodes", cost_matrix_rbobject__get_num_nodes, 0 );
  rb_define_method( TspKit_CostMatrix, "weights", cost_matrix_rbobject__get_narr_weights, 0 );

  // CostMatrix methods
  rb_define_method( TspKit_CostMatrix, "validate", cost_matrix_rbobject__validate, 0 );
  rb_define_method( TspKit_CostMatrix, "distance_between", cost_matrix_rbobject__distance_between, 2 );
  rb_define_method( TspKit_CostMatrix, "all_distances_from", cost_matrix_rbobject__all_distances_from, 1 );
  rb_define_method( TspKit_CostMatrix, "to_distance_rank", cost_matrix_rbobject__to_distance_rank, 1 );
}
