# frozen_string_literal: true

require 'helpers'
require_relative '../../support/owned_numo_storage'

describe TspKit::Nodes::CostMatrix do
  let(:data) { Numo::DFloat[[0, 1, 2], [1, 0, 3], [2, 3, 0]] }
  let(:original) { Numo::DFloat[[0, 1, 2], [1, 0, 3], [2, 3, 0]] }
  let(:replacement) { original * 2 }
  let(:views) do
    base = Numo::DFloat.cast(Array.new(5) { |i| Array.new(5) { |j| (i - j).abs } })
    [base[1..3, 1..3], base[[4, 2, 0], [4, 2, 0]], data.transpose, data.reverse, data.to_swapped]
  end

  it_behaves_like 'owned Numo storage', :weights, [3], ->(object) { object.distance_between(0, 1) }, 2.0
  it 'rejects randomization of a frozen wrapper' do
    expect { described_class.from_data(data).freeze.random! }.to raise_error(FrozenError)
  end
end
