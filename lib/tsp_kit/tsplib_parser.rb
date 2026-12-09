# frozen_string_literal: true

module TspKit
  module File
    class TspLib
      # Stateful strict line parser. EOF terminates all subsequent input.
      class Parser
        attr_reader :section

        def initialize
          @section = :headers
          @line = 0
        end

        # Adds one line, rejecting duplicate fields/IDs and malformed tokens.
        # Repeated COMMENT lines are joined with newlines.
        # @param text [String] source line
        # @param attributes [Hash] accumulated attributes
        # @return [void]
        def add_line(text, attributes)
          @line += 1
          text = text.strip
          return if @section == :eof || text.empty? || text.start_with?('#')
          return @section = :eof if text.casecmp?('EOF')

          parse_line(text, attributes)
        rescue ArgumentError => e
          raise ArgumentError, "line #{@line}: #{e.message}"
        end

        private

        def parse_line(text, attributes)
          if text == 'NODE_COORD_SECTION'
            raise ArgumentError, 'Duplicate NODE_COORD_SECTION' unless @section == :headers

            @section = :node_coord_section
            attributes['NODE_COORDS'] = {}
          elsif @section == :headers
            parse_header(text, attributes)
          else
            parse_coordinate(text, attributes)
          end
        end

        def parse_header(text, attributes)
          name, value = text.split(/\s*:\s*/, 2)
          unless Validation::HEADERS.include?(name) && value
            raise ArgumentError, "Unsupported or malformed header #{name.inspect}"
          end
          raise ArgumentError, "Duplicate #{name}" if attributes.key?(name) && name != 'COMMENT'

          attributes[name] = name == 'COMMENT' ? [attributes[name], value].compact.join("\n") : value
        end

        def parse_coordinate(text, attributes)
          fields = text.split
          raise ArgumentError, 'NODE_COORD_SECTION: expected ID and two coordinates' unless fields.size == 3

          id = Validation.integer(fields[0], 'node ID')
          rows = attributes.fetch('NODE_COORDS')
          raise ArgumentError, "Duplicate node ID #{id}" if rows.key?(id)

          rows[id] = fields.drop(1).map { |value| Validation.number(value, "node #{id}") }
        end
      end
    end
  end
end
