# frozen_string_literal: true

require 'helpers'
require_relative '../../support/randomizer_checks'

describe TspKit::Nodes::CostMatrix do
  [-1, Float::NAN, Float::INFINITY, -Float::INFINITY, Complex(1, 0), '10', nil, 10**400].each do |maximum|
    it "rejects #{maximum.inspect} without changing weights or advancing the RNG" do
      nodes = described_class.new(3)
      expect(rejected_randomizer_preserves_state(nodes, :weights, maximum)).to eq([ArgumentError, true, true])
    end
  end

  [0, 1, 3, 100].each do |maximum|
    it "generates identical weights for Integer/Float maximum #{maximum}" do
      nodes = described_class.new(3)
      Numo::NArray.srand(123)
      integer_result = nodes.random!(maximum).dup
      Numo::NArray.srand(123)
      expect(nodes.random!(maximum.to_f)).to be_narray_like(integer_result)
    end
  end

  it 'produces valid weights within finite bounds' do
    nodes = described_class.new(10)
    result = nodes.random!(Float::MAX)
    expect([nodes.validate, result.min >= 0, result.max <= Float::MAX]).to eq([true, true, true])
  end

  def ordinary_matrix_reference
    Numo::NArray.srand(123)
    raw = Numo::DFloat.new(3, 3).rand * 50.0
    expected = raw + raw.transpose
    3.times { |i| expected[i, i] = 0 }
    expected
  end

  it 'retains the seeded ordinary Float sequence' do
    expected = ordinary_matrix_reference
    Numo::NArray.srand(123)
    expect(described_class.new(3).random!(100.0)).to be_narray_like(expected)
  end

  it 'keeps subnormal maximum bounds despite interpolation rounding' do
    maximum = Float::MIN * Float::EPSILON * 3
    values = described_class.new(30).random!(maximum)
    expect(values.max).to be <= maximum
  end
end
