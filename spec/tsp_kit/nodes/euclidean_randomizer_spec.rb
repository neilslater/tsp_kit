# frozen_string_literal: true

require 'helpers'
require_relative '../../support/randomizer_checks'

describe TspKit::Nodes::Euclidean do
  [nil, [], [0..1], [0..1, nil], 3..1, 0..Float::INFINITY, -Float::INFINITY..0,
   -Float::MAX..Float::MAX, 0..(10**400), 'a'..'z', ..1, 0..].each do |limits|
    it "rejects #{limits.inspect} without changing locations or advancing the RNG" do
      nodes = described_class.new(3, 2)
      expect(rejected_randomizer_preserves_state(nodes, :locations, limits)).to eq([ArgumentError, true, true])
    end
  end

  it 'supports zero spans and independent dimensions' do
    result = described_class.new(3, 2).random!([5..5, -1..-1])
    expect(result).to be_narray_like(Numo::DFloat[[5, -1], [5, -1], [5, -1]])
  end

  it 'retains the seeded ordinary range sequence' do
    Numo::NArray.srand(123)
    expected = (Numo::DFloat.new(3, 2).rand * [10.0, 20.0]) + [-5.0, 0.0]
    Numo::NArray.srand(123)
    expect(described_class.new(3, 2).random!([-5..5, 0...20])).to be_narray_like(expected)
  end

  it 'keeps finite output within the supplied endpoints' do
    result = described_class.new(100, 2).random!(1e308..Float::MAX)
    expect([result.isfinite.all?, result.min >= 1e308, result.max <= Float::MAX]).to eq([true, true, true])
  end
end
