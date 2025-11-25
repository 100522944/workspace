#include "vector.hpp"
#include <cmath>
#pragma once
#ifndef RENDER_RAY_HPP
#define RENDER_RAY_HPP

namespace render {

  class Ray {
  public:
    Ray(Vector const & origin, Vector const & direction) : O(origin), D(direction.normalize()) { }

    [[nodiscard]] Vector const & origin() const noexcept { return O; }

    [[nodiscard]] Vector const & direction() const noexcept { return D; }

  private:
    Vector O;
    Vector D;
  };

}  // namespace render
#endif
