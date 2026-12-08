# frozen_string_literal: true

require 'helpers'
require 'open3'
require 'rbconfig'
require 'yard'

describe YARD::CLI::Stats do
  let(:checker) { File.expand_path('../../../scripts/check_documentation.rb', __dir__) }

  def documentation_status(source)
    Tempfile.create(['yard-control', '.rb']) do |file|
      file.write(source)
      file.flush
      Open3.capture2e(RbConfig.ruby, checker, file.path).last
    end
  end

  it 'fails for an undocumented public object' do
    expect(documentation_status("class MissingDocumentation; end\n")).not_to be_success
  end

  it 'fails for a YARD warning' do
    expect(documentation_status("# A fixture.\n# @invalid_tag value\nclass DocumentedFixture; end\n")).not_to be_success
  end

  it 'accepts documented public objects and excludes private ones' do
    source = "# A fixture.\nclass DocumentedFixture\n# @private\nclass Internal; end\nend\n"
    expect(documentation_status(source)).to be_success
  end
end
