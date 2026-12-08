# frozen_string_literal: true

require 'helpers'
require_relative '../../support/owned_numo_storage'

describe TspKit::Nodes::Euclidean do
  let(:data) { Numo::DFloat[[0, 0], [3, 4], [6, 8], [9, 12]] }
  let(:original) { Numo::DFloat[[0, 0], [3, 4], [6, 8], [9, 12]] }
  let(:replacement) { Numo::DFloat[[0, 0], [6, 8], [12, 16], [18, 24]] }
  let(:views) do
    base = Numo::DFloat.new(8, 4).seq
    [base[1..4, 1..2], base[[6, 4, 1, 0], [3, 1]], base[0..6, 0..1].reverse,
     base[true, true].transpose, data.to_swapped]
  end

  it_behaves_like 'owned Numo storage', :locations, [4, 2], ->(object) { object.distance_between(0, 1) }, 10.0

  it 'calculates the logical distance for an offset view' do
    base = Numo::DFloat[[99, 99], [0, 0], [3, 4], [6, 8]]
    expect(described_class.from_data(base[1..3, true]).distance_between(0, 1)).to be_within(1e-12).of(5)
  end

  it 'rejects dimensions before narrowing without allocating large buffers' do
    expect { described_class.from_data(Numo::DFloat.new(2**32, 0)) }.to raise_error(RangeError)
  end

  def compacted_conversions(object)
    Array.new(5) do
      GC.verify_compaction_references(double_heap: true, toward: :empty)
      [object.to_cost_matrix.distance_between(0, 1), object.to_distance_rank(2).closest_nodes.to_a.map(&:sort)]
    end
  end

  it 'roots conversion destinations through allocations and compaction' do
    expect(compacted_conversions(described_class.from_data(data)))
      .to all(eq([5.0, [[1, 2], [0, 2], [1, 3], [1, 2]]]))
  end

  it 'rejects randomization of a frozen wrapper' do
    expect { described_class.from_data(data).freeze.random! }.to raise_error(FrozenError)
  end

  it 'keeps conversion objects alive when each allocation triggers GC' do
    object = described_class.from_data(data)
    result, rank = with_gc_stress do
      [object.to_cost_matrix.distance_between(0, 1), object.to_distance_rank(2)]
    end
    expect([result, rank.num_nodes]).to eq([5.0, 4])
  end
end
