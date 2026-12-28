# TspKit

TspKit is an experimental Ruby/C foundation for travelling-salesperson algorithms.
It currently provides Euclidean nodes, cost matrices, nearest-neighbour ranks,
and an indexed Prim queue. A working greedy or Lin–Kernighan solver is not yet
implemented: `Solver#run` raises `NotImplementedError`, and `Solution` and
`GreedySolver` are unfinished workspaces.

The planned solver is inspired by Keld Helsgaun's
[An Effective Implementation of the Lin-Kernighan Traveling Salesman Heuristic](http://akira.ruc.dk/~keld/research/LKH/LKH-2.0/DOC/LKH_REPORT.pdf).

TSPLIB TSP/EUC_2D files supply coordinates. TspKit uses **unrounded Euclidean
edge lengths**: published TSPLIB integer scores describe a different objective.
A supplied reference tour rescored with TspKit is a feasible upper bound,
not a proved optimum for the unrounded objective.

## Installation

TspKit supports Ruby 3.3, 3.4, 4.0, and 4.1. It uses
[`numo-narray-alt`](https://rubygems.org/gems/numo-narray-alt) 0.10.9.
A C compiler and the normal Ruby native-extension build tools are required.

Install the gem:

```sh
gem install tsp_kit
```

For development, install dependencies and run a clean build:

```sh
bundle install
bundle exec rake clobber
bundle exec rake
```

The final command compiles the C extension and runs the complete spec suite.
Run `bundle exec rake gem` to build `pkg/tsp_kit-0.0.1.gem`.

## Array API

Public numerical values use explicit Numo types:

- coordinates, weights, penalties, and distances use `Numo::DFloat`;
- node identifiers, ranks, and solution indexes use `Numo::Int32`;
- two-dimensional arrays use conventional row-major shapes. For example,
  Euclidean coordinates have shape `[num_nodes, num_dims]`.

Legacy top-level `NArray` values and legacy Marshal files are not supported.

## Contributing

1. Fork it ( https://github.com/slobo777/tsp_kit/fork )
2. Create your feature branch (`git checkout -b my-new-feature`)
3. Commit your changes (`git commit -am 'Add some feature'`)
4. Push to the branch (`git push origin my-new-feature`)
5. Create a new Pull Request

## TSPLIB imports

`TspKit::File::TspLib.read_file(path).nodes` supports TSP/EUC_2D geometry with
4–1,000,000 nodes. TYPE, DIMENSION, EDGE_WEIGHT_TYPE and NODE_COORD_SECTION are
required; NAME and COMMENT are optional. Repeated COMMENT lines are joined.
Other duplicate headers, unsupported fields/sections, invalid numbers, repeated
IDs, missing IDs, and coordinate rows without exactly two values raise
`ArgumentError`. IDs may occur out of order but must cover 1..DIMENSION.
Blank lines and hash comments are ignored; optional EOF terminates input.
Coordinates use finite decimal values (including scientific notation).
Parsed coordinates are copied and deeply frozen; each `nodes` call returns
an independent node collection. Direct hash construction validates the same
geometry contract and reports field/node context.

## Array ownership

Euclidean, CostMatrix and DistanceRank imports copy logical Numo values into
owned, packed row-major arrays. Views, indexed/reversed slices, transposes,
byte-swapped and frozen inputs are supported; later changes to an input do not
change the imported object. Accessors remain mutable, so element edits affect
the object. Native entry points check shape/layout and refresh backing pointers;
reshaping or freeing accessor storage makes it unusable until valid storage is
restored. Clone, dup and Marshal reconstruction have independent arrays.
Repeated initialization or direct replacement through initialize_copy is rejected.
Wrapper freezing prevents randomization and rank resizing/completion; it is
shallow, so freeze the exposed array too if element mutation must be prevented.

## Numeric contracts

Coordinates must be finite real values; explicit cost matrices must be finite,
symmetric, nonnegative and zero on every diagonal entry. `CostMatrix#validate`
is a non-mutating Boolean numeric check. Imports reject invalid numeric data
with `ArgumentError`. Scalar queries check the entries they consume; ranking
and matrix conversion validate the whole input once at entry. Mutable array
edits are checked again at consumption. Non-real values are rejected before
Numo can discard imaginary components.

Euclidean kernels use a scaled norm, preserving tiny and large representable
distances. Finite coordinates whose computed distance exceeds the double range
raise `RangeError`; they never return Infinity to sorting/search code. No
all-pairs prevalidation or persistent dense matrix is added to coordinate nodes.
Finite costs above 1e300 remain ordinary edges, and rankings exclude the source
ID even with zero-cost ties. Reciprocal completion validates rows and matching
node counts, constructs the union of the original prefixes, and changes the
receiver only on success. Its existing rectangular representation can still
require O(n²) storage for a high-degree hub; bounded candidate layouts remain
future work.

Randomizers reject negative matrix maxima, non-real/non-finite bounds, malformed
ranges and descending or overflowing spans before consuming RNG values or
changing arrays. Zero maxima and equal endpoints are supported. Ordinary seeded
Float sequences are preserved; Integer maxima now use Float arithmetic (so
`random!(1)` no longer produces all zeros). Results are clamped to their finite
endpoints to account for rounding, including exclusive ranges.

Run `bundle exec ruby -Ilib scripts/benchmark_nodes.rb` after a release build to
measure scalar, bulk and ranking paths in 2–10 dimensions. The output labels the
unrounded metric and reports medians of five runs.
