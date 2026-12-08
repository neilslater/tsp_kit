# frozen_string_literal: true

require 'helpers'
require_relative '../support/owned_numo_storage'

describe TspKit::DistanceRank do
  let(:data) { Numo::Int32[[1, 2], [0, 2], [0, 1]] }
  let(:original) { Numo::Int32[[1, 2], [0, 2], [0, 1]] }
  let(:replacement) { Numo::Int32[[2, 1], [2, 0], [1, 0]] }
  let(:views) do
    base = Numo::Int32[[99, 99], [1, 2], [0, 2], [0, 1]]
    [base[1..3, true], base[[3, 2, 1], true], data.transpose.transpose, data.to_swapped]
  end

  it_behaves_like 'owned Numo storage', :closest_nodes, [3, 2],
                  ->(object) { object.resize(2).closest_nodes.to_a }, [[2, 1], [2, 0], [1, 0]]

  it 'honors a frozen wrapper on resize' do
    expect { described_class.from_data(data).freeze.resize(2) }.to raise_error(FrozenError)
  end
end
