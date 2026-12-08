#ifndef TSP_KIT_NUMO_HELPERS_H
#define TSP_KIT_NUMO_HELPERS_H

#include <ruby.h>
#include <stdint.h>
#include <limits.h>
#include <math.h>
#include <numo/narray.h>
#include <numo/intern.h>

/* Check element and byte products before allocation or indexing. */
static inline size_t
tsp_checked_count(size_t rows, size_t columns, size_t width)
{
  if (columns && rows > SIZE_MAX / columns) rb_raise(rb_eRangeError, "Array size overflow");
  size_t count = rows * columns;
  if (width && count > SIZE_MAX / width) rb_raise(rb_eRangeError, "Array byte size overflow");
  return count;
}

static inline VALUE
tsp_numo_new(VALUE klass, int rank, const int *dimensions)
{
  size_t *shape = ALLOCA_N(size_t, rank);
  int i;

  for (i = 0; i < rank; i++) {
    shape[i] = (size_t)dimensions[i];
  }
  return nary_new(klass, rank, shape);
}

static inline VALUE
tsp_numo_cast(VALUE klass, VALUE object)
{
  return rb_funcall(klass, rb_intern("cast"), 1, object);
}

static inline VALUE
tsp_numo_clone(VALUE object)
{
  return rb_funcall(object, rb_intern("clone"), 0);
}

static inline narray_t *
tsp_numo_metadata(VALUE object)
{
  narray_t *narray;

  GetNArray(object, narray);
  return narray;
}

static inline void *
tsp_numo_read_pointer(VALUE object)
{
  return na_get_pointer_for_read(object);
}

static inline void *
tsp_numo_write_pointer(VALUE object)
{
  return na_get_pointer_for_write(object);
}

static inline void *
tsp_numo_read_write_pointer(VALUE object)
{
  return na_get_pointer_for_read_write(object);
}

/* Reject non-real Ruby values before Numo can silently discard imaginary parts. */
static inline VALUE tsp_numo_real_cast(VALUE input) {
  if (RB_TYPE_P(input, T_ARRAY)) {
    for (long i = 0; i < RARRAY_LEN(input); i++) {
      VALUE row = rb_ary_entry(input, i);
      if (!RB_TYPE_P(row, T_ARRAY)) rb_raise(rb_eArgError, "Expected rows of finite real numbers");
      for (long j = 0; j < RARRAY_LEN(row); j++) {
        VALUE value = rb_ary_entry(row, j);
        if (!rb_obj_is_kind_of(value, rb_cNumeric) || rb_obj_is_kind_of(value, rb_cComplex) || !isfinite(NUM2DBL(value)))
          rb_raise(rb_eArgError, "Expected finite real numbers");
      }
    }
  } else if (!rb_obj_is_kind_of(input, numo_cNArray) || rb_obj_is_kind_of(input, numo_cDComplex) ||
             rb_obj_is_kind_of(input, numo_cSComplex) || rb_obj_is_kind_of(input, numo_cRObject)) {
    rb_raise(rb_eArgError, "Expected real numeric Numo storage or an array of rows");
  }
  return tsp_numo_cast(numo_cDFloat, input);
}

/* Fresh row-major, native-endian storage, including for frozen/view inputs. */
static inline VALUE
tsp_numo_owned_copy(VALUE array)
{
  narray_t *metadata = tsp_numo_metadata(array);
  VALUE copy = nary_new(CLASS_OF(array), metadata->ndim, metadata->shape);
  rb_funcall(copy, rb_intern("store"), 1, array);
  RB_GC_GUARD(array);
  return copy;
}

static inline void *
tsp_numo_checked_pointer(VALUE array, int rows, int columns, int write)
{
  if (NIL_P(array)) rb_raise(rb_eArgError, "Uninitialized native array object");
  narray_t *metadata = tsp_numo_metadata(array);
  if (metadata->ndim != 2 || metadata->shape[0] != (size_t)rows ||
      metadata->shape[1] != (size_t)columns || NA_TYPE(metadata) != NARRAY_DATA_T ||
      TEST_COLUMN_MAJOR(array) || TEST_BYTE_SWAPPED(array)) {
    rb_raise(rb_eArgError, "Array shape or layout changed; expected packed row-major storage");
  }
  return write ? tsp_numo_read_write_pointer(array) : tsp_numo_read_pointer(array);
}

#endif
