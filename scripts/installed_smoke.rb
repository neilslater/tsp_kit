# frozen_string_literal: true

require 'tsp_kit'

root = File.realpath(Gem.loaded_specs.fetch('tsp_kit').full_gem_path)
loaded = $LOADED_FEATURES.select { |path| path.include?('/tsp_kit/') || path.end_with?('/tsp_kit.rb') }
abort 'Checkout code loaded' unless loaded.all? { |path| File.realpath(path).start_with?("#{root}/") }
abort 'Documentation file loaded' if loaded.any? { |path| path.end_with?('/api_docs.rb') }
abort 'Wrong Utils namespace' unless TspKit::Utils.is_a?(Class) && TspKit::Utils.const_defined?(:OneTree)
nodes = TspKit::Nodes::Euclidean.from_data([[0, 0], [3, 4], [0, 1]])
abort 'Native distance failed' unless (nodes.distance_between(0, 1) - 5.0).abs < 1e-12
abort 'Parser failed' unless TspKit::File::TspLib.read_file(ARGV.fetch(0)).dimension == 130
puts "Loaded installed gem: #{root}"
