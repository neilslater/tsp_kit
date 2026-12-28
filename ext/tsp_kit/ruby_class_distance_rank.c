// ext/tsp_kit/ruby_class_distance_rank.c

#include "ruby_class_distance_rank.h"
#include "ruby_class_euclidean_nodes.h"
#include "ruby_class_cost_matrix.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Ruby bindings for training data arrays - the deeper implementation is in
//  struct_distance_rank.c
//

static const rb_data_type_t distance_rank_data_type = {
  .wrap_struct_name = "TspKit::DistanceRank",
  .function = {
    .dmark = (RUBY_DATA_FUNC)distance_rank__gc_mark,
    .dfree = (RUBY_DATA_FUNC)distance_rank__destroy,
    .dsize = distance_rank__memsize,
    .dcompact = (RUBY_DATA_FUNC)distance_rank__gc_compact
  },
  .flags = RUBY_TYPED_FREE_IMMEDIATELY
};

VALUE distance_rank_as_ruby_class( DistanceRank *distance_rank , VALUE klass ) {
  return TypedData_Wrap_Struct( klass, &distance_rank_data_type, distance_rank );
}

VALUE distance_rank_alloc(VALUE klass) {
  return distance_rank_as_ruby_class( distance_rank__create(), klass );
}

DistanceRank *get_distance_rank_struct( VALUE obj ) {
  DistanceRank *distance_rank;
  TypedData_Get_Struct( obj, DistanceRank, &distance_rank_data_type, distance_rank );
  return distance_rank;
}

void assert_value_wraps_distance_rank( VALUE obj ) {
  if (!rb_typeddata_is_kind_of(obj, &distance_rank_data_type)) {
    rb_raise( rb_eTypeError, "Expected a DistanceRank object, but got something else" );
  }
}

/* Document-class: TspKit::DistanceRank
 *
 */

////////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Network method definitions
//

/* @overload initialize( num_nodes, max_rank )
 * Creates a new TspKit::DistanceRank
 * @param [Integer] num_nodes ...
 * @param [Integer] max_rank ...
 * @return [TspKit::DistanceRank] new TspKit::DistanceRank
 */
VALUE distance_rank_rbobject__initialize( VALUE self, VALUE rv_num_nodes, VALUE rv_max_rank ) {
  DistanceRank *distance_rank = get_distance_rank_struct( self );
  rb_check_frozen(self);
  if (distance_rank->closest_nodes_shape) rb_raise(rb_eArgError, "Object already initialized");
  int num_nodes, max_rank;

  num_nodes = NUM2INT( rv_num_nodes );
  if (num_nodes < 3 || num_nodes > 10000000) {
    rb_raise(rb_eArgError, "num_nodes %d is outside accepted range 3..10000000", num_nodes);
  }

  max_rank = NUM2INT( rv_max_rank );
  if ( max_rank < 2 || max_rank > (num_nodes - 1) ) {
    rb_raise(rb_eArgError, "max_rank %d is outside accepted range 2..%d", max_rank, num_nodes - 1);
  }

  distance_rank__init( distance_rank, NUM2INT( rv_num_nodes ), NUM2INT( rv_max_rank ) );

  return self;
}

/* @overload clone
 * When cloned, the returned DistanceRank has deep copies of C data.
 * @return [TspKit::DistanceRank] new
 */
VALUE distance_rank_rbobject__initialize_copy( VALUE copy, VALUE orig ) {
  DistanceRank *distance_rank_copy;
  DistanceRank *distance_rank_orig;

  if (copy == orig) return copy;
  rb_check_frozen(copy);
  distance_rank_orig = get_distance_rank_struct( orig );
  distance_rank_copy = get_distance_rank_struct( copy );

  if (distance_rank_copy->closest_nodes_shape) rb_raise(rb_eArgError, "Object already initialized");
  distance_rank__deep_copy( distance_rank_copy, distance_rank_orig );
  RB_GC_GUARD(orig);

  return copy;
}

/* @!attribute [r] num_nodes
 * Description goes here
 * @return [Integer]
 */
VALUE distance_rank_rbobject__get_num_nodes( VALUE self ) {
  DistanceRank *distance_rank = get_distance_rank_struct( self );
  distance_rank__refresh(distance_rank);
  return INT2NUM( distance_rank->num_nodes );
}

/* @!attribute [r] max_rank
 * Description goes here
 * @return [Integer]
 */
VALUE distance_rank_rbobject__get_max_rank( VALUE self ) {
  DistanceRank *distance_rank = get_distance_rank_struct( self );
  distance_rank__refresh(distance_rank);
  return INT2NUM( distance_rank->max_rank );
}

/* @!attribute [r] closest_nodes
 * Description goes here
 * @return [Numo::Int32]
 */
VALUE distance_rank_rbobject__get_narr_closest_nodes( VALUE self ) {
  DistanceRank *distance_rank = get_distance_rank_struct( self );
  distance_rank__refresh(distance_rank);
  return distance_rank->narr_closest_nodes;
}

////////////////////////////////////////////////////////////////////////////////////////////////////


/* @overload from_data( closest_nodes )
 * Creates a TspKit::DistanceRank from a two-dimensional Numo array.
 *
 * @return [TspKit::DistanceRank] new instance
 */
VALUE distance_rank_rbclass__from_data( VALUE self, VALUE rv_closest_nodes) {
  narray_t *narr;
  int num_nodes, max_rank;
  VALUE rv_dr;
  DistanceRank *dr;

  rv_closest_nodes = tsp_numo_cast(numo_cInt32, rv_closest_nodes);
  narr = tsp_numo_metadata(rv_closest_nodes);
  if (narr->ndim != 2) {
    rb_raise(rb_eArgError, "closest_nodes array should have rank 2, but is rank %d", narr->ndim);
  }

  if (narr->shape[0] > INT_MAX || narr->shape[1] > INT_MAX)
    rb_raise(rb_eRangeError, "Array dimension exceeds native index range");

  num_nodes = (int)narr->shape[0];
  max_rank = (int)narr->shape[1];

  if (num_nodes < 3 || num_nodes > 10000000) {
    rb_raise(rb_eArgError, "num_nodes %d is outside accepted range 3..10000000", num_nodes);
  }

  if (max_rank < 2 || max_rank > (num_nodes-1)) {
    rb_raise(rb_eArgError, "max_rank %d is outside accepted range 2..%d", max_rank, num_nodes-1);
  }

  // Possible TODO - check that contents of distance_rank are valid

  tsp_checked_count((size_t)num_nodes, (size_t)max_rank, sizeof(int32_t));
  rv_closest_nodes = tsp_numo_owned_copy(rv_closest_nodes);
  rv_dr = distance_rank_alloc( self );
  dr = get_distance_rank_struct( rv_dr );
  dr->num_nodes = num_nodes;
  dr->max_rank = max_rank;
  dr->narr_closest_nodes = rv_closest_nodes;
  dr->closest_nodes = (int *)tsp_numo_read_write_pointer(rv_closest_nodes);
  dr->closest_nodes_shape = ALLOC_N( int, 2 );
  dr->closest_nodes_shape[0] = num_nodes;
  dr->closest_nodes_shape[1] = max_rank;
  RB_GC_GUARD(rv_closest_nodes);
  return rv_dr;
}

/* @overload resize( new_max_rank )
 * Re-sizes distance rank to new max rank. When increasing size, it does not recalculate extra distances
 * so the main use of this is to reduce the max_rank
 *
 * @return [TspKit::DistanceRank] self
 */
VALUE distance_rank_rbobject__resize( VALUE self, VALUE rv_new_max_rank ) {
  rb_check_frozen(self);
  DistanceRank *distance_rank = get_distance_rank_struct( self );
  distance_rank__refresh(distance_rank);
  int new_max_rank = NUM2INT(rv_new_max_rank);

  if (new_max_rank < 2 || new_max_rank > (distance_rank->num_nodes - 1)) {
    rb_raise(rb_eArgError, "new_max_rank %d is outside accepted range 2..%d", new_max_rank, distance_rank->num_nodes-1);
  }

  distance_rank__resize( distance_rank, new_max_rank );

  return self;
}


/* @overload bidirectional( nodes, rank_cutoff )
 * Ajusts distance rank to cover bidirectional links. If node A has node B in the adjacency list, then
 * B will have A in its list
 *
 * @return [TspKit::DistanceRank] self
 */
VALUE distance_rank_rbobject__bidirectional(VALUE self, VALUE rv_nodes, VALUE rv_rank_cutoff) {
  rb_check_frozen(self);
  DistanceRank *rank = get_distance_rank_struct(self);
  distance_rank__refresh(rank);
  NodeType type = get_node_type_from_rv(rv_nodes);
  void *nodes;
  int n;
  if (type == NODE_EUC) {
    EuclideanNodes *value = get_euclidean_nodes_struct(rv_nodes);
    euclidean_nodes__refresh(value);
    euclidean_nodes__validate(value);
    nodes = value;
    n = value->num_nodes;
  } else {
    CostMatrix *value = get_cost_matrix_struct(rv_nodes);
    cost_matrix__refresh(value);
    cost_matrix__assert_valid(value);
    nodes = value;
    n = value->num_nodes;
  }
  int cutoff = NUM2INT(rv_rank_cutoff);
  if (n != rank->num_nodes || cutoff < 2 || cutoff >= n)
    rb_raise(rb_eArgError, "Node counts must match and cutoff must be in 2...num_nodes");
  VALUE result = distance_rank_alloc(CLASS_OF(self));
  DistanceRank *destination = get_distance_rank_struct(result);
  distance_rank__complete(destination, rank, nodes, distance_fn_of(type), cutoff);
  /* Commit only after all allocation, validation and numeric work succeeds. */
  DistanceRank old = *rank;
  *rank = *destination;
  *destination = old;
  RB_GC_GUARD(result);
  RB_GC_GUARD(rv_nodes);
  return self;
}


////////////////////////////////////////////////////////////////////////////////////////////////////

void init_distance_rank_class( ) {
  // DistanceRank instantiation and class methods
  rb_define_alloc_func( TspKit_DistanceRank, distance_rank_alloc );
  rb_define_method( TspKit_DistanceRank, "initialize", distance_rank_rbobject__initialize, 2 );
  rb_define_method( TspKit_DistanceRank, "initialize_copy", distance_rank_rbobject__initialize_copy, 1 );
  rb_define_singleton_method( TspKit_DistanceRank, "from_data", distance_rank_rbclass__from_data, 1 );

  // DistanceRank attributes
  rb_define_method( TspKit_DistanceRank, "num_nodes", distance_rank_rbobject__get_num_nodes, 0 );
  rb_define_method( TspKit_DistanceRank, "max_rank", distance_rank_rbobject__get_max_rank, 0 );
  rb_define_method( TspKit_DistanceRank, "closest_nodes", distance_rank_rbobject__get_narr_closest_nodes, 0 );
  rb_define_method( TspKit_DistanceRank, "resize", distance_rank_rbobject__resize, 1 );

  rb_define_method( TspKit_DistanceRank, "bidirectional", distance_rank_rbobject__bidirectional, 2 );
}
