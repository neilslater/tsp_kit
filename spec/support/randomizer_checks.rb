# frozen_string_literal: true

def rejected_randomizer_preserves_state(nodes, accessor, input)
  before = nodes.public_send(accessor).to_a
  Numo::NArray.srand(123)
  expected_random = Numo::DFloat.new(5).rand.to_a
  Numo::NArray.srand(123)
  error = randomizer_error(nodes, input)
  [error, nodes.public_send(accessor).to_a == before, Numo::DFloat.new(5).rand.to_a == expected_random]
end

def randomizer_error(nodes, input)
  nodes.random!(input)
  nil
rescue ArgumentError => e
  e.class
end
