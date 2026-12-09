# frozen_string_literal: true

require 'helpers'
require 'rbconfig'
require 'yard'

describe YARD::CLI::Stats do
  let(:checker) { File.expand_path('../../../scripts/check_documentation.rb', __dir__) }

  def documentation_passes?(source)
    Tempfile.create(['yard-control', '.rb']) do |file|
      file.write(source)
      file.flush
      system(RbConfig.ruby, checker, file.path, out: File::NULL, err: %i[child out])
    end
  end

  it 'fails for an undocumented public object' do
    expect(documentation_passes?("class MissingDocumentation; end\n")).to be(false)
  end

  it 'fails for a YARD warning' do
    expect(documentation_passes?("# A fixture.\n# @invalid_tag value\nclass DocumentedFixture; end\n")).to be(false)
  end

  it 'accepts documented public objects and excludes private ones' do
    source = "# A fixture.\nclass DocumentedFixture\n# @private\nclass Internal; end\nend\n"
    expect(documentation_passes?(source)).to be(true)
  end
end
