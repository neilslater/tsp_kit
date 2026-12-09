# frozen_string_literal: true

require 'open3'
require 'rbconfig'

library = ARGV.fetch(0) { "lib/tsp_kit/tsp_kit.#{RbConfig::CONFIG.fetch('DLEXT')}" }
flags = RUBY_PLATFORM.include?('darwin') ? ['-gU'] : ['-D', '--defined-only']
output, status = Open3.capture2e('nm', *flags, library)
abort output unless status.success?
symbols = output.lines.filter_map { |line| line.split.last if line.match?(/\s[ABDRSTVW]\s/i) }
symbols.map! { |name| name.delete_prefix('_') } if RUBY_PLATFORM.include?('darwin')
abort "Unexpected native exports: #{symbols.inspect}" unless symbols.sort == ['Init_tsp_kit']
puts 'Native exports: Init_tsp_kit only'
