# frozen_string_literal: true

require 'helpers'

describe TspKit do
  it 'keeps solution arrays alive through compaction' do
    solution = TspKit::Solution.new(4)
    solution.ids[0] = 3
    solution.node_idx[3] = 1
    GC.verify_compaction_references(expand_heap: true, toward: :empty)
    expect([solution.ids[0], solution.node_idx[3]]).to eq([3, 1])
  end

  it 'keeps one-tree arrays alive through compaction' do
    tree = TspKit::Utils::OneTree.new(4)
    tree.node_penalties[0] = 2.5
    tree.node_ids[1] = 3
    GC.verify_compaction_references(expand_heap: true, toward: :empty)
    expect([tree.node_penalties[0], tree.node_ids[1], tree.parents[1]]).to eq([2.5, 3, -1])
  end

  it 'retains the native data when copying a solver subclass' do
    solver_class = Class.new(TspKit::GreedySolver)
    expect(solver_class.new(4).dup).to be_an_instance_of(solver_class).and have_attributes(num_nodes: 4)
  end

  it 'rejects a different native type as a copy source' do
    solution = TspKit::Solution.allocate
    solver = TspKit::GreedySolver.new(4)
    expect { solution.send(:initialize_copy, solver) }.to raise_error(TypeError)
  end
end
