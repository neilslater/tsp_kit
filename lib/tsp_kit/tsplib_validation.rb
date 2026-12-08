# frozen_string_literal: true

module TspKit
  # Parsers and adapters for external file formats.
  module File
    class TspLib
      # @private
      # Shared lexical and semantic validation for files and direct construction.
      class Validation
        DECIMAL = /\A[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?\z/
        HEADERS = %w[NAME COMMENT TYPE DIMENSION EDGE_WEIGHT_TYPE].freeze

        def initialize(attributes)
          raise ArgumentError, 'Expected a TSPLIB attribute Hash' unless attributes.is_a?(Hash)

          @attributes = attributes
        end

        def validated
          unknown = @attributes.keys - HEADERS - ['NODE_COORDS']
          raise ArgumentError, "Unsupported fields: #{unknown.inspect}" unless unknown.empty?

          @attributes.merge('TYPE' => supported('TYPE', 'TSP'), 'DIMENSION' => dimension,
                            'EDGE_WEIGHT_TYPE' => supported('EDGE_WEIGHT_TYPE', 'EUC_2D'),
                            'NODE_COORDS' => coordinates)
        end

        def self.integer(value, field)
          return Integer(value.to_s, 10) if value.is_a?(Integer) || (value.is_a?(String) && /\A\d+\z/.match?(value))

          raise ArgumentError, "#{field}: expected an integer"
        end

        def self.number(value, field)
          lexical = value.is_a?(String) && DECIMAL.match?(value)
          numeric = value.is_a?(Numeric) && value.real?
          converted = if lexical
                        Float(value.sub(/\.(?=[eE]|\z)/, '.0'), exception: false)
                      elsif numeric
                        Float(value, exception: false)
                      end
          return converted if converted&.finite?

          raise ArgumentError, "#{field}: expected a finite real coordinate"
        end

        private

        def supported(field, expected)
          value = @attributes[field]
          return expected if value.is_a?(String) && value.strip.upcase == expected

          raise ArgumentError, "#{field}: expected #{expected}"
        end

        def dimension
          value = self.class.integer(@attributes['DIMENSION'], 'DIMENSION')
          return value if (4..1_000_000).cover?(value)

          raise ArgumentError, 'DIMENSION: expected 4..1000000'
        end

        def coordinates
          rows = @attributes['NODE_COORDS']
          unless rows.is_a?(Hash) && rows.size == dimension && rows.keys.all? do |id|
            id.is_a?(Integer) && (1..dimension).cover?(id)
          end
            raise ArgumentError, 'NODE_COORDS: IDs must cover 1..DIMENSION exactly'
          end

          rows.to_h { |id, row| [id, coordinate_row(id, row)] }.freeze
        end

        def coordinate_row(id, row)
          unless row.is_a?(Array) && row.size == 2
            raise ArgumentError,
                  "NODE_COORDS node #{id}: expected exactly two coordinates"
          end

          row.map { |value| self.class.number(value, "NODE_COORDS node #{id}") }.freeze
        end
      end
    end
  end
end
