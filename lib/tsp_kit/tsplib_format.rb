# frozen_string_literal: true

require_relative 'tsplib_validation'
require_relative 'tsplib_parser'

module TspKit
  module File
    # A validated TSP/EUC_2D geometry, interpreted with unrounded Euclidean costs.
    # Coordinates are copied and deeply frozen; NAME and COMMENT are optional.
    class TspLib
      attr_reader :name, :comment, :type, :dimension, :edge_weight_type, :node_coords

      # Supported TSPLIB problem types.
      VALID_TYPES = ['TSP'].freeze
      # Supported TSPLIB edge-weight encodings (geometry only, no integer rounding).
      VALID_EDGE_WEIGHT_TYPES = ['EUC_2D'].freeze

      def initialize(attributes)
        data = Validation.new(attributes).validated
        @name, @comment = data.values_at('NAME', 'COMMENT')
        @type, @dimension, @edge_weight_type = data.values_at('TYPE', 'DIMENSION', 'EDGE_WEIGHT_TYPE')
        @node_coords = data.fetch('NODE_COORDS')
      end

      # Reads a strict TSPLIB file; blank lines and hash comments are ignored.
      # EOF is optional and terminal. Unsupported headers/sections are rejected.
      # @param file_path [String] source path
      # @return [TspLib]
      # @raise [ArgumentError] malformed or unsupported problem, with line/field context
      def self.read_file(file_path)
        parser = Parser.new
        attributes = {}
        ::File.foreach(file_path) { |line| parser.add_line(line, attributes) }
        new(attributes)
      rescue ArgumentError => e
        raise ArgumentError, "#{file_path}: #{e.message}"
      end

      # Converts geometry to independent nodes with unrounded Euclidean distances.
      # Published rounded TSPLIB optima are not optima for this metric.
      # @return [TspKit::Nodes::Euclidean]
      def nodes
        TspKit::Nodes::Euclidean.from_data(Array.new(dimension) { |index| node_coords.fetch(index + 1) })
      end

      # Backward-compatible name for {#nodes}.
      alias get_nodes nodes
    end
  end
end
