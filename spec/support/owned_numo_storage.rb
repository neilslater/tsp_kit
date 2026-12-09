# frozen_string_literal: true

RSpec.shared_examples 'owned Numo storage' do |accessor, arguments, consume, replacement_result|
  it 'materializes offset and indexed views into independent packed storage' do
    views.each do |view|
      imported = described_class.from_data(view)
      expect(imported.public_send(accessor)).to be_narray_like(view)
    end
  end

  it 'copies frozen inputs into mutable owned storage' do
    imported = described_class.from_data(data.freeze)
    expect(imported.public_send(accessor).frozen?).to be(false)
  end

  it 'does not alias caller storage' do
    imported = described_class.from_data(data)
    data[] = 0
    expect(imported.public_send(accessor)).to be_narray_like(original)
  end

  it 'keeps clone and dup independent, including from frozen arrays' do
    object = described_class.from_data(data)
    object.public_send(accessor).freeze
    copies = [object.clone, object.dup]
    copies.each { |copy| copy.public_send(accessor)[] = 0 }
    expect(object.public_send(accessor)).to be_narray_like(original)
  end

  it 'rejects reshaped accessor storage before native consumption' do
    object = described_class.from_data(data)
    object.public_send(accessor).reshape!(data.size)
    expect { consume.call(object) }.to raise_error(ArgumentError, /shape or layout/)
  end

  it 'rejects freed accessor storage without using cached pointers' do
    object = described_class.from_data(data)
    object.public_send(accessor).free
    expect { consume.call(object) }.to raise_error(RuntimeError, /unallocated/)
  end

  it 'refreshes pointers after same-shape backing replacement' do
    object = described_class.from_data(data)
    object.public_send(accessor).send(:initialize_copy, replacement)
    expect(consume.call(object)).to eq(replacement_result)
  end

  it 'rejects operations and copying on incomplete objects' do
    object = described_class.allocate
    expect_argument_errors(-> { consume.call(object) }, -> { object.dup })
  end

  it 'rejects repeated initialization and direct replacement copying' do
    object = described_class.from_data(data)
    expect_argument_errors(-> { object.send(:initialize, *arguments) },
                           -> { object.send(:initialize_copy, described_class.from_data(data)) })
  end

  it 'preserves owned storage through Marshal and compaction' do
    object = marshal_round_trip(described_class.from_data(data))
    GC.verify_compaction_references(double_heap: true, toward: :empty)
    expect(object.public_send(accessor)).to be_narray_like(original)
  end
end

def with_gc_stress
  previous = GC.stress
  GC.stress = true
  yield
ensure
  GC.stress = previous
end
