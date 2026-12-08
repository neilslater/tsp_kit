# frozen_string_literal: true

require 'helpers'

describe TspKit::DistanceRank do
  it 'keeps finite costs above the old absence sentinel' do
    nodes = TspKit::Nodes::CostMatrix.from_data(
      [[0, 1, 2, 1e301], [1, 0, 3, 1e301], [2, 3, 0, 1e301], [1e301, 1e301, 1e301, 0]]
    )
    rows = nodes.to_distance_rank(3).closest_nodes.to_a
    expect(rows.each_with_index.map { |row, i| row.sort == ((0...4).to_a - [i]) }).to all(be(true))
  end

  def complete_neighbours?(matrix)
    matrix.each_with_index.all? { |row, i| row.sort == ((0...matrix.size).to_a - [i]) }
  end

  it 'excludes the source even for coincident nodes and zero matrices' do
    inputs = [TspKit::Nodes::Euclidean.new(4, 2), TspKit::Nodes::CostMatrix.new(4)]
    rows = inputs.map { |nodes| nodes.to_distance_rank(3).closest_nodes.to_a }
    expect(rows.map { |matrix| complete_neighbours?(matrix) }).to all(be(true))
  end

  def expected_union(rows, cutoff)
    union = rows.map { |row| row.take(cutoff).reject(&:negative?) }
    union.map(&:dup).each_with_index { |row, i| row.each { |id| union[id] |= [i] } }
    union.map(&:sort)
  end

  it 'counts a final-row hub before filling or reading reciprocal rows' do
    rows = [[9, 1]] + Array.new(8) { [9, 0] } + [[0, 1]]
    rank = described_class.from_data(rows)
    rank.bidirectional(TspKit::Nodes::CostMatrix.new(10), 2)
    expect(rank.closest_nodes.to_a.map { |row| row.reject(&:negative?).sort }).to eq(expected_union(rows, 2))
  end

  it 'preserves the original prefix union when cutoff exceeds stored width' do
    rows = [[1, 2], [0, 2], [0, 1], [0, 1]]
    rank = described_class.from_data(rows)
    rank.bidirectional(TspKit::Nodes::CostMatrix.new(4), 3)
    expect(rank.closest_nodes.to_a.map { |row| row.reject(&:negative?).sort }).to eq(expected_union(rows, 3))
  end

  it 'allows completely empty rows without sorting invalid indexes' do
    rank = described_class.new(4, 2)
    rank.bidirectional(TspKit::Nodes::CostMatrix.new(4), 2)
    expect(rank.closest_nodes.to_a).to eq(Array.new(4) { [-1, -1] })
  end

  it 'matches an independent union model across reproducible random rows' do
    random = Random.new(123)
    results = Array.new(20) { reciprocal_model_case?(random) }
    expect(results).to all(be(true))
  end

  def reciprocal_model_case?(random)
    rows = Array.new(10) { |i| ((0...10).to_a - [i]).sample(3, random: random) }
    rank = described_class.from_data(rows)
    rank.bidirectional(TspKit::Nodes::CostMatrix.new(10), 2)
    rank.closest_nodes.to_a.map { |row| row.reject(&:negative?).sort } == expected_union(rows, 2)
  end

  def rejected_completion(rank, nodes)
    original = rank.closest_nodes.to_a
    error = begin
      rank.bidirectional(nodes, 2)
      nil
    rescue ArgumentError, RangeError => e
      e.class
    end
    [error, rank.closest_nodes.to_a == original]
  end

  it 'leaves ranks unchanged when a computed distance overflows' do
    rank = described_class.from_data([[1, 2], [0, 2], [0, 1]])
    nodes = TspKit::Nodes::Euclidean.from_data([[Float::MAX, 0], [-Float::MAX, 0], [0, 0]])
    expect(rejected_completion(rank, nodes)).to eq([RangeError, true])
  end

  it 'rejects invalid coordinates before modifying ranks' do
    rank = described_class.from_data([[1, 2], [0, 2], [0, 1]])
    nodes = TspKit::Nodes::Euclidean.new(3, 2)
    nodes.locations[0, 0] = Float::NAN
    expect(rejected_completion(rank, nodes)).to eq([ArgumentError, true])
  end

  it 'rejects invalid costs before modifying ranks' do
    rank = described_class.from_data([[1, 2], [0, 2], [0, 1]])
    nodes = TspKit::Nodes::CostMatrix.new(3)
    nodes.weights[2, 2] = Float::NAN
    expect(rejected_completion(rank, nodes)).to eq([ArgumentError, true])
  end

  [[0, 2], [1, 1], [1, 3], [-2, -1], [-1, 1]].each do |row|
    it "rejects unsafe rank row #{row.inspect} before native indexing" do
      rank = described_class.from_data([row, [0, 2], [0, 1]])
      expect(rejected_completion(rank, TspKit::Nodes::CostMatrix.new(3))).to eq([ArgumentError, true])
    end
  end

  it 'rejects mismatched node counts' do
    rank = described_class.new(4, 2)
    expect(rejected_completion(rank, TspKit::Nodes::CostMatrix.new(3))).to eq([ArgumentError, true])
  end
end
