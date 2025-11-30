#include "vector.hpp"
#include <cmath>
#pragma once
#ifndef RENDER_RAY_HPP
 #define RENDER_RAY_HPP

namespace render {

  /// Simple geometric ray defined by an origin and a direction.
  ///
  /// The direction is always stored in normalized form.
  class Ray {
  public:
    /// Constructs a ray with the given origin and direction.
    ///
    /// The direction vector is normalized internally.
    Ray(Vector const & origin, Vector const & direction) : O(origin), D(direction.normalize()) { }

    /// Returns the origin point of the ray.
    [[nodiscard]] Vector const & origin() const noexcept { return O; }

    /// Returns the (normalized) direction vector of the ray.
    [[nodiscard]] Vector const & direction() const noexcept { return D; }

  private:
    /// Origin point of the ray.
    Vector O;
    /// Normalized direction vector of the ray.
    Vector D;
  };

}  // namespace render
#endif
