# frozen_string_literal: true

# tsp_kit/spec/helpers.rb
require 'tsp_kit'
require 'tempfile'

def marshal_round_trip(object)
  Tempfile.create do |file|
    object.save(file.path)
    object.class.load(file.path)
  end
end

def expect_argument_errors(*operations)
  errors = operations.map do |operation|
    operation.call
    nil
  rescue ArgumentError => e
    e.class
  end
  expect(errors).to all(eq(ArgumentError))
end

def push_all(queue, entries)
  entries.each { |entry| queue.push(*entry) }
end

def pop_pairs(queue, count)
  Array.new(count) { [queue.peek_payload, queue.pop] }
end

def pop_entries(queue, count)
  Array.new(count) do
    [queue.peek, queue.peek_priority, queue.peek_payload, queue.pop]
  end
end

def expected_pop_entries(entries)
  entries.map { |id, priority, payload| [id, priority, payload, id] }
end

def execute_queue_steps(queue, steps)
  steps.map do |inputs, expected|
    push_all(queue, inputs)
    pop_entries(queue, expected.length)
  end
end

def exercise_queue_batches(queue, batches, final_ids)
  collected = batches.flat_map do |ids, pop_count, payload|
    ids.each { |id| queue.push(id, rand, payload) }
    Array.new(pop_count) { queue.pop }
  end
  final_ids.each { |id| queue.push(id, rand, batches.length + 1) }
  [collected.sort, queue.pop]
end

def ruby_distances(nodes, pairs)
  pairs.map do |from, to|
    delta = nodes.locations[from, true] - nodes.locations[to, true]
    Math.sqrt((delta * delta).sum)
  end
end

def expect_cost_matrix_for(matrix, nodes)
  expected = Numo::DFloat.cast(Array.new(nodes.num_nodes) do |from|
    Array.new(nodes.num_nodes) { |to| nodes.distance_between(from, to) }
  end)
  weights_matcher = be_narray_like(expected).and be_narray_like(matrix.weights.transpose)
  expect(matrix).to be_a(TspKit::Nodes::CostMatrix).and have_attributes(weights: weights_matcher)
end

def expected_neighbor_rows(nodes, count)
  nodes.num_nodes.times.map do |node_id|
    (0...nodes.num_nodes).reject { |id| id == node_id }
                         .sort_by { |id| nodes.distance_between(node_id, id) }.first(count)
  end
end

def shuffled_values(generator, seed, size = 10)
  generator.srand(seed)
  values = Numo::Int32.zeros(size).seq
  generator.shuffle_narray(values)
  values.to_a
end

# Integer arrays compare exactly; floating arrays use finite per-element tolerances.
require_relative 'support/narray_comparison'

RSpec::Matchers.define :be_narray_like do |expected_narray, atol: 1e-9, rtol: 1e-9|
  match do |given|
    NArrayComparison.match?(given, expected_narray, atol: atol, rtol: rtol)
  end

  failure_message do |given|
    "Expected #{given.inspect} to match #{expected_narray.inspect} (atol=#{atol}, rtol=#{rtol})"
  end
end

def expect_bidirectional_connections(distance_rank)
  rows = distance_rank.closest_nodes.to_a
  rows.each_with_index do |connections, node_id|
    connections.reject(&:negative?).each do |other_id|
      expect(rows[other_id]).to include(node_id)
    end
  end
end
