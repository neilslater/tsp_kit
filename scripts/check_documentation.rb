# frozen_string_literal: true

require 'yard'

# Use YARD's own counting and visibility rules, including aliases and attributes.
class CompleteDocumentation < YARD::CLI::Stats
  attr_reader :missing

  def output(name, data, undoc = nil)
    @missing = (@missing || 0) + (undoc || 0)
    super
  end
end

stats = CompleteDocumentation.new
stats.run('--list-undoc', '--fail-on-warning', '--no-cache', '--no-save', '--no-private',
          *(ARGV.empty? ? ['lib/**/*.rb'] : ARGV))
abort 'Public documentation is incomplete' if stats.missing.positive?
