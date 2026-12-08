// ext/tsp_kit/struct_distance_rank.h

//////////////////////////////////////////////////////////////////////////////////////////////////
//
//  Definition for DistanceRank and declarations for its memory management
//

#ifndef STRUCT_DISTANCE_RANK_H
#define STRUCT_DISTANCE_RANK_H

#include <ruby.h>
#include "numo_helpers.h"

typedef struct _distance_rank_raw {
  int num_nodes;
  int max_rank;
  int *closest_nodes_shape;
  volatile VALUE narr_closest_nodes;
  int32_t *closest_nodes;
  } DistanceRank;

#include "combined_nodes.h"

DistanceRank *distance_rank__create();

void distance_rank__init( DistanceRank *distance_rank, int num_nodes, int max_rank );

void distance_rank__destroy( DistanceRank *distance_rank );

void distance_rank__gc_mark( DistanceRank *distance_rank );
void distance_rank__gc_compact( DistanceRank *distance_rank );

void distance_rank__deep_copy( DistanceRank *distance_rank_copy, DistanceRank *distance_rank_orig );

void distance_rank__refresh(DistanceRank *value);
size_t distance_rank__memsize(const void *address);

////////////////////////////////////////////////////////////////////////////////////////////////////

void distance_rank__fill(DistanceRank *rank, void *nodes, int n, int max_rank, DISTANCEARRAYFN distances_from);

void distance_rank__resize( DistanceRank *distance_rank, int new_max_rank );

void distance_rank__complete(DistanceRank *destination, DistanceRank *source, void *nodes,
                             DISTANCEFN distance, int cutoff);

#endif
