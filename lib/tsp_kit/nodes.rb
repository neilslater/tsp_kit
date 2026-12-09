# frozen_string_literal: true

module TspKit
  class Nodes
    # @private
    # Preflight real double bounds before mutating state or advancing Numo's RNG.
    module RandomBounds
      def self.finite(value)
        unless value.is_a?(Numeric) && value.real? && value.finite?
          raise ArgumentError, 'Randomizer bounds must be finite real numbers'
        end

        result = value.to_f
        raise ArgumentError, 'Randomizer bounds must fit a finite double' unless result.finite?

        result
      end

      def self.range(range)
        raise ArgumentError, 'Randomizer limits must be ranges' unless range.is_a?(Range)

        first, last = [range.begin, range.end].map { |value| finite(value) }
        span = last - first
        raise ArgumentError, 'Randomizer ranges must have finite nonnegative spans' unless span.finite? && span >= 0

        [first, span, last]
      end

      def self.coordinates(shape, bounds)
        offsets, sizes, = bounds.transpose
        result = (Numo::DFloat.new(*shape).rand * sizes) + offsets
        bounds.each_with_index do |(first, _span, last), index|
          result[true, index] = result[true, index].clip(first, last)
        end
        result
      end

      def self.weights(shape, maximum)
        raise ArgumentError, 'Randomizer maximum must be nonnegative' if maximum.negative?

        random = Numo::DFloat.new(*shape).rand * (maximum / 2.0)
        result = (random + random.transpose(1, 0)).clip(0.0, maximum)
        shape.first.times { |index| result[index, index] = 0.0 }
        result
      end

      def self.destination(array, frozen_wrapper)
        raise FrozenError, 'Cannot randomize frozen nodes or arrays' if frozen_wrapper || array.frozen?

        array
      end
    end

    # Adds Ruby conveniences to native Euclidean node collections.
    class Euclidean
      # Randomises finite locations using Numo's RNG; seed with Numo::NArray.srand.
      # Bounds must be finite and ascending, with finite spans; equal bounds work.
      # Floating interpolation can round to the upper endpoint, even for ... ranges.
      # Invalid bounds leave locations and RNG state unchanged.
      # @param [Range,Array<Range>] limits defaults 0..100
      # @return [Numo::DFloat] altered locations table
      def random!(limits = 0.0..100.0)
        target = RandomBounds.destination(locations, frozen?)
        bounds = normalize_limits(limits)
        target[] = RandomBounds.coordinates(target.shape, bounds)
      end

      private

      def normalize_limits(limits)
        limits = Array.new(num_dims, limits) unless limits.is_a?(Array)
        raise ArgumentError, 'Expected one randomizer range per dimension' unless limits.size == num_dims

        limits.map { |limit| RandomBounds.range(limit) }
      end
    end

    # Adds Ruby conveniences to native cost-matrix node collections.
    class CostMatrix
      # Randomises finite symmetric weights using Numo's RNG; diagonal remains zero.
      # Integer and Float maxima use identical arithmetic, including odd integers.
      # Invalid bounds leave weights and RNG state unchanged. Zero is allowed.
      # Floating arithmetic can round to the upper endpoint.
      # @param max [Numeric] finite nonnegative upper bound for generated weights
      # @return [Numo::DFloat] altered weights table
      def random!(max = 100.0)
        target = RandomBounds.destination(weights, frozen?)
        maximum = RandomBounds.finite(max)
        target[] = RandomBounds.weights(target.shape, maximum)
        target
      end
    end
  end
end
