# frozen_string_literal: true

require 'helpers'

describe TspKit::File::TspLib do
  let(:attributes) do
    { 'TYPE' => 'TSP', 'DIMENSION' => '4', 'EDGE_WEIGHT_TYPE' => 'EUC_2D',
      'NODE_COORDS' => { 1 => [0, 0], 2 => [1, 0], 3 => [1, 1], 4 => [0, 1] } }
  end
  let(:source) do
    "TYPE: TSP\nDIMENSION: 4\nEDGE_WEIGHT_TYPE: EUC_2D\nNODE_COORD_SECTION\n1 0 0\n2 1 0\n3 1 1\n4 0 1\n"
  end

  def read_source(text)
    Tempfile.create do |file|
      file.write(text)
      file.flush
      described_class.read_file(file.path)
    end
  end

  %w[TYPE DIMENSION EDGE_WEIGHT_TYPE NODE_COORDS].each do |field|
    it "rejects missing #{field}" do
      expect { described_class.new(attributes.except(field)) }.to raise_error(ArgumentError, /#{field}/)
    end
  end

  ['4junk', '4.0', nil, -1, 1_000_001].each do |dimension|
    it "rejects dimension #{dimension.inspect}" do
      expect do
        described_class.new(attributes.merge('DIMENSION' => dimension))
      end.to raise_error(ArgumentError, /DIMENSION/)
    end
  end

  [Float::NAN, Float::INFINITY, -Float::INFINITY, Complex(1, 2), 'NaN', '1e999', 'bad', '1_000'].each do |value|
    it "rejects coordinate #{value.inspect}" do
      attributes['NODE_COORDS'][1] = [value, 0]
      expect { described_class.new(attributes) }.to raise_error(ArgumentError, /node 1/)
    end
  end

  [nil, {}, { 1 => [0, 0] }, { 0 => [0, 0], 2 => [1, 0], 3 => [1, 1], 4 => [0, 1] }].each do |coordinates|
    it "rejects incomplete coordinates #{coordinates.inspect}" do
      expect { described_class.new(attributes.merge('NODE_COORDS' => coordinates)) }.to raise_error(ArgumentError)
    end
  end

  [nil, [0], [0, 1, 2]].each do |row|
    it "rejects coordinate row #{row.inspect}" do
      attributes['NODE_COORDS'][1] = row
      expect { described_class.new(attributes) }.to raise_error(ArgumentError, /two coordinates/)
    end
  end

  it 'rejects non-hash construction and unsupported direct metadata' do
    expect_argument_errors(-> { described_class.new(nil) }, lambda {
      described_class.new(attributes.merge('CAPACITY' => 4))
    })
  end

  it 'copies and deeply freezes parsed coordinates' do
    problem = described_class.new(attributes)
    attributes['NODE_COORDS'][1][0] = 99
    expect([problem.node_coords[1], problem.node_coords.frozen?,
            problem.node_coords[1].frozen?]).to eq([[0.0, 0.0], true, true])
  end

  it 'creates independent nodes retaining the unrounded metric' do
    problem = described_class.new(attributes)
    problem.nodes.locations[0, 0] = 99
    expect(problem.nodes.distance_between(0, 2)).to be_within(1e-12).of(Math.sqrt(2))
  end

  [
    ['DIMENSION: 4', "DIMENSION: 4\nDIMENSION: 4"],
    ['TYPE: TSP', 'TYPE: ATSP'],
    ['EDGE_WEIGHT_TYPE: EUC_2D', 'EDGE_WEIGHT_TYPE: GEO'],
    ['TYPE: TSP', 'CAPACITY: 5'],
    ['TYPE: TSP', 'TYPE TSP'],
    ['NODE_COORD_SECTION', "NODE_COORD_SECTION\nNODE_COORD_SECTION"],
    ['NODE_COORD_SECTION', 'EDGE_WEIGHT_SECTION'],
    ['1 0 0', '1 invalid 0'],
    ['1 0 0', '1 NaN 0'],
    ['1 0 0', '1 1e999 0'],
    ['1 0 0', '1 1_000 0'],
    ['1 0 0', '1x 0 0'],
    ['1 0 0', '1 0'],
    ['1 0 0', '1 0 0 0'],
    ['2 1 0', '1 1 0'],
    ['4 0 1', ''],
    ['4 0 1', '5 0 1'],
    ['4 0 1', "4 0 1\n5 2 2"]
  ].each do |before, after|
    it "rejects file replacement #{before.inspect} with #{after.inspect}" do
      expect { read_source(source.sub(before, after)) }.to raise_error(ArgumentError)
    end
  end

  it 'reports source path and line for malformed coordinates' do
    expect { read_source(source.sub('2 1 0', '2 invalid 0')) }.to raise_error(ArgumentError, /line 6: node 2/)
  end

  it 'accepts out-of-order IDs, scientific notation, blanks, comments and terminal EOF' do
    text = source.sub("1 0 0\n2 1 0", "\n# comment\n2 +1.0e0 -0.0\n1 .0 0.")
    text << "EOF\n1 broken\n"
    expect(read_source(text).node_coords).to eq(described_class.new(attributes).node_coords)
  end

  it 'accepts optional metadata and repeated COMMENT lines' do
    text = "NAME: square\nCOMMENT: first\nCOMMENT: second\n#{source}"
    expect(read_source(text)).to have_attributes(name: 'square', comment: "first\nsecond")
  end

  %w[1. 1.e0 +1.E+0 .1e1].each do |coordinate|
    it "accepts decimal coordinate #{coordinate} consistently across supported Rubies" do
      text = source.sub('2 1 0', "2 #{coordinate} 0")
      expect(read_source(text).node_coords[2]).to eq([1.0, 0.0])
    end
  end

  { 'a280' => [2586.7696475631597, 2579], 'ch130' => [6110.860949680391, 6110] }.each do |name, scores|
    it "rescores the supplied #{name} tour with both explicitly labelled metrics" do
      nodes = described_class.read_file("data/#{name}.tsp").nodes
      tokens = File.read("data/#{name}.opt.tour").split('TOUR_SECTION').last.split
      ids = tokens.take_while { |token| token != '-1' && token != 'EOF' }.map { |token| Integer(token) - 1 }
      costs = ids.each_index.map { |index| nodes.distance_between(ids[index], ids[(index + 1) % ids.size]) }
      expect([costs.sum, costs.sum(&:round)]).to match([be_within(1e-9).of(scores[0]), scores[1]])
    end
  end
end
