# frozen_string_literal: true

require 'bundler'
require 'rbconfig'
require 'rubygems/package'
require 'tmpdir'

# Installs only this gem into a disposable directory, using existing dependencies.
module PackageCheck
  def self.validate_files(package)
    files = Gem::Package.new(package).spec.files
    required = %w[LICENSE.txt README.md lib/tsp_kit.rb ext/tsp_kit/extconf.rb ext/tsp_kit/tsp_kit.c]
    abort 'Missing package sources' unless (required - files).empty?
    return if files.all? { |path| path.match?(%r{\A(?:LICENSE\.txt|README\.md|lib/.*\.rb|ext/.*\.(?:c|h|rb))\z}) }

    abort 'Unexpected files in gem'
  end

  def self.run
    smoke = File.expand_path('installed_smoke.rb', __dir__)
    fixture = File.expand_path('../data/ch130.tsp', __dir__)
    Dir.mktmpdir('tsp-kit-package') do |directory|
      package = File.join(directory, 'tsp_kit.gem')
      built = system(RbConfig.ruby, '-S', 'gem', 'build', 'tsp_kit.gemspec', '--output', package)
      abort 'Gem build failed' unless built

      validate_files(package)
      install_and_load(package, directory, smoke, fixture)
    end
  end

  def self.install_and_load(package, directory, smoke, fixture)
    dependencies = %w[numo-narray-alt csv].map { |name| Gem.loaded_specs.fetch(name).cache_file }
    environment = { 'GEM_HOME' => directory, 'GEM_PATH' => directory,
                    'RUBYLIB' => nil, 'RUBYOPT' => nil }
    Bundler.with_unbundled_env do
      commands = [
        [RbConfig.ruby, '-S', 'gem', 'install', *dependencies, '--local', '--no-document'],
        [RbConfig.ruby, '-S', 'gem', 'install', package, '--local', '--no-document'],
        [RbConfig.ruby, smoke, fixture]
      ]
      commands.each do |command|
        abort 'Package smoke check failed' unless system(environment, *command, chdir: directory)
      end
    end
  end
end

PackageCheck.run
