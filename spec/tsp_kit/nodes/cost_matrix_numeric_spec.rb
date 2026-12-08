# frozen_string_literal: true

require 'helpers'

describe TspKit::Nodes::CostMatrix do
  [0, 1, 2].product([Float::NAN, Float::INFINITY, -Float::INFINITY, 1, -1]).each do |index, value|
    it "rejects diagonal #{index} containing #{value.inspect}" do
      nodes = described_class.new(3)
      nodes.weights[index, index] = value
      expect(nodes.validate).to be(false)
    end
  end

  [Float::NAN, Float::INFINITY, -Float::INFINITY, -1].product([[0, 1], [1, 0]]).each do |value, (i, j)|
    it "rejects weight #{i},#{j} containing #{value.inspect}" do
      weights = Numo::DFloat.zeros(3, 3)
      weights[i, j] = weights[j, i] = value
      expect { described_class.from_data(weights) }.to raise_error(ArgumentError)
    end
  end

  [[0, 1], [1, 0]].each do |i, j|
    it "rejects asymmetry at #{i},#{j}" do
      nodes = described_class.new(3)
      nodes.weights[i, j] = 1
      expect(nodes.validate).to be(false)
    end
  end

  it 'preserves signed zero and large finite weights' do
    nodes = described_class.from_data([[-0.0, 1e301, 0], [1e301, 0, 1e301], [0, 1e301, 0]])
    expect(nodes).to have_attributes(weights: be_narray_like(Numo::DFloat[[-0.0, 1e301, 0],
                                                                          [1e301, 0, 1e301], [0, 1e301, 0]]))
  end

  [->(n) { n.distance_between(0, 1) }, ->(n) { n.all_distances_from(0) }, ->(n) { n.to_distance_rank(2) }]
    .each_with_index do |operation, index|
    it "rejects invalid mutated costs at boundary #{index}" do
      nodes = described_class.new(3)
      nodes.weights[0, 1] = Float::INFINITY
      expect { operation.call(nodes) }.to raise_error(ArgumentError)
    end
  end

  it 'preserves Boolean validation and does not mutate invalid weights' do
    nodes = described_class.new(3)
    nodes.weights[2, 2] = 9
    expect([nodes.validate, nodes.weights[2, 2]]).to eq([false, 9.0])
  end
end
