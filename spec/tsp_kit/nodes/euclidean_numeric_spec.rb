# frozen_string_literal: true

require 'helpers'

describe TspKit::Nodes::Euclidean do
  [Float::NAN, Float::INFINITY, -Float::INFINITY, Complex(1, 0), '1', nil].each do |value|
    it "rejects invalid input coordinates #{value.inspect}" do
      expect { described_class.from_data([[value, 0], [1, 0], [0, 1]]) }.to raise_error(ArgumentError)
    end
  end

  it 'rejects complex Numo storage before discarding imaginary parts' do
    expect { described_class.from_data(Numo::DComplex.zeros(3, 2)) }.to raise_error(ArgumentError)
  end

  it 'rejects non-finite Numo coordinates at import' do
    expect { described_class.from_data(Numo::DFloat[[0, 0], [Float::NAN, 0], [0, 1]]) }.to raise_error(ArgumentError)
  end

  { 1e-200 => 1e-200, 1e200 => 1e200, 1e301 => 1e301 }.each do |coordinate, distance|
    it "preserves representable distance #{distance}" do
      nodes = described_class.from_data([[0, 0], [coordinate, 0], [0, 0]])
      actual = [nodes.distance_between(0, 1), nodes.all_distances_from(0)[1], nodes.to_cost_matrix.weights[0, 1]]
      expect(actual.map { |value| value / distance }).to all(be_within(1e-14).of(1))
    end
  end

  (2..10).each do |dimensions|
    it "agrees with a hypot oracle in #{dimensions} dimensions" do
      row = Array.new(dimensions) { |index| (index + 1) * 1e200 }
      nodes = described_class.from_data([Array.new(dimensions, 0), row, Array.new(dimensions, 0)])
      reference = row.reduce(0.0) { |norm, value| Math.hypot(norm, value) }
      expect(nodes.distance_between(0, 1) / reference).to be_within(1e-14).of(1)
    end
  end

  it 'keeps zero, coincident nodes and signed zero valid' do
    nodes = described_class.from_data([[0, -0.0], [0, 0], [-0.0, -0.0]])
    expect(nodes.all_distances_from(0)).to be_narray_like(Numo::DFloat[0, 0, 0])
  end

  [
    ->(nodes) { nodes.distance_between(0, 1) },
    ->(nodes) { nodes.all_distances_from(0) },
    :to_cost_matrix.to_proc,
    ->(nodes) { nodes.to_distance_rank(2) }
  ].each_with_index do |operation, index|
    it "raises on true distance overflow at boundary #{index}" do
      nodes = described_class.from_data([[Float::MAX, 0], [-Float::MAX, 0], [0, 0]])
      expect { operation.call(nodes) }.to raise_error(RangeError, /distance/)
    end

    it "rejects coordinate mutation before consumption at boundary #{index}" do
      nodes = described_class.new(3, 2)
      nodes.locations[1, 0] = Float::NAN
      expect { operation.call(nodes) }.to raise_error(ArgumentError, /finite/)
    end
  end

  it 'detects norm overflow even when each coordinate subtraction is finite' do
    nodes = described_class.from_data([[0, 0], [Float::MAX, Float::MAX], [0, 0]])
    expect { nodes.distance_between(0, 1) }.to raise_error(RangeError)
  end

  it 'rejects invalid coordinates restored from trusted Marshal data' do
    nodes = described_class.new(3, 2)
    nodes.locations[0, 0] = Float::NAN
    expect { marshal_round_trip(nodes) }.to raise_error(ArgumentError)
  end
end
