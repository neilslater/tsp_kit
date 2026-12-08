# frozen_string_literal: true

require 'helpers'

describe NArrayComparison do
  [
    [Numo::DFloat[Float::NAN], Numo::DFloat[1], false],
    [Numo::DFloat[1], Numo::DFloat[Float::NAN], false],
    [Numo::DFloat[Float::INFINITY], Numo::DFloat[Float::INFINITY], false],
    [Numo::DFloat[-Float::INFINITY], Numo::DFloat[1], false],
    [Numo::Int32[65_536], Numo::Int32[0], false],
    [Numo::UInt64[(2**64) - 1], Numo::UInt64[(2**64) - 2], false],
    [Numo::Int32[1, 2], Numo::Int64[1, 2], true],
    [Numo::Int32[1], Numo::DFloat[1], false],
    [Numo::DFloat[[1]], Numo::DFloat[1], false],
    [[1], Numo::DFloat[1], false],
    [Numo::DFloat[1], [1], false],
    [Numo::DFloat[], Numo::DFloat[], true]
  ].each do |actual, expected, result|
    it "compares #{actual.inspect} with #{expected.inspect} as #{result}" do
      expect(be_narray_like(expected).matches?(actual)).to eq(result)
    end
  end

  it 'does not dilute one bad value in a large array' do
    values = Numo::DFloat.zeros(10_000)
    values[0] = 0.001
    expect(values).not_to be_narray_like(Numo::DFloat.zeros(10_000))
  end

  it 'supports explicit absolute tolerances' do
    expect(Numo::DFloat[1.001]).to be_narray_like(Numo::DFloat[1], atol: 0.002, rtol: 0)
  end

  it 'supports relative tolerances for large finite values' do
    expect(Numo::DFloat[1.001e200]).to be_narray_like(Numo::DFloat[1e200], atol: 0, rtol: 0.002)
  end

  it 'avoids overflow in differences and tolerance arithmetic' do
    expect(Numo::DFloat[-Float::MAX]).not_to be_narray_like(Numo::DFloat[Float::MAX], atol: 0, rtol: 1.5)
  end

  it 'rejects invalid tolerances' do
    expect { be_narray_like(Numo::DFloat[1], atol: -1).matches?(Numo::DFloat[1]) }.to raise_error(ArgumentError)
  end
end
