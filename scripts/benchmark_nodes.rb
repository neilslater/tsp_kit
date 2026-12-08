# frozen_string_literal: true

require 'tsp_kit'

# Small reproducible CPU benchmark; no claims about large-instance memory use.
module NodeBenchmark
  def self.median_time
    Array.new(5) do
      start = Process.clock_gettime(Process::CLOCK_MONOTONIC)
      yield
      Process.clock_gettime(Process::CLOCK_MONOTONIC) - start
    end.sort[2]
  end

  def self.run
    puts 'metric=euclidean_unrounded; nodes=500; median of 5; seconds'
    puts 'dimensions,scalar_50000,bulk_500_rows,rank_20'
    (2..10).each { |dimensions| puts measure(dimensions).join(',') }
  end

  def self.nodes(dimensions)
    data = Array.new(500) { |i| Array.new(dimensions) { |j| ((i * 37) + (j * 13)) % 997 / 10.0 } }
    TspKit::Nodes::Euclidean.from_data(data)
  end

  def self.measure(dimensions)
    nodes = self.nodes(dimensions)
    scalar = median_time { 50_000.times { nodes.distance_between(0, 499) } }
    bulk = median_time { 500.times { |i| nodes.all_distances_from(i) } }
    rank = median_time { nodes.to_distance_rank(20) }
    [dimensions, scalar, bulk, rank]
  end
end

NodeBenchmark.run
