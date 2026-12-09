# frozen_string_literal: true

module NArrayComparison
  FLOAT_TYPES = [Numo::SFloat, Numo::DFloat].freeze
  INTEGER_TYPES = [Numo::Int8, Numo::Int16, Numo::Int32, Numo::Int64,
                   Numo::UInt8, Numo::UInt16, Numo::UInt32, Numo::UInt64].freeze

  def self.match?(actual, expected, atol:, rtol:)
    validate_tolerances(atol, rtol)

    return false unless actual.is_a?(Numo::NArray) && expected.is_a?(Numo::NArray)
    return false unless actual.shape == expected.shape

    compare_values(actual, expected, atol, rtol)
  end

  def self.validate_tolerances(*values)
    return if values.all? { |value| value.is_a?(Numeric) && value.real? && value.finite? && value >= 0 }

    raise ArgumentError, 'Tolerances must be finite and nonnegative'
  end

  def self.compare_values(actual, expected, atol, rtol)
    types = [actual.class, expected.class]
    return actual.to_a == expected.to_a if types.all? { |type| INTEGER_TYPES.include?(type) }
    return false unless types.all? { |type| FLOAT_TYPES.include?(type) }

    actual.to_a.flatten.zip(expected.to_a.flatten).all? do |left, right|
      close?(left, right, atol, rtol)
    end
  end

  def self.close?(left, right, atol, rtol)
    return false unless left.finite? && right.finite?

    # Rational arithmetic avoids overflow in subtraction and tolerance scaling.
    (left.to_r - right.to_r).abs <= atol.to_r + (rtol.to_r * right.to_r.abs)
  end
end
