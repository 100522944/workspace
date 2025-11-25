#ifndef RENDER_SPHERE_HPP
#define RENDER_SPHERE_HPP
#pragma once

#include "material.hpp"
#include "vector.hpp"
using namespace std;

namespace render {

  /**
   * @brief Represents a sphere in 3D space.
   *
   * A sphere is defined by the position of its center (C ≡ (cx, cy, cz))
   * and its radius r. It may also hold the name of the material that
   * describes its optical properties.
   */

  class Sphere {
  public:
    // Constructors
    Sphere();
    Sphere(Vector const & c, double r, Material mat);

    // Accessors
    [[nodiscard]] Vector const & get_center() const noexcept;
    [[nodiscard]] double get_radius() const noexcept;
    [[nodiscard]] Material const & get_material() const noexcept;

    // Mutators
    void set_center(Vector const & c) noexcept;
    void set_radius(double r);
    void set_material(Material const & mat);

  private:
    Vector center;  // Center of the cylinder
    double radius;  // Radius
    Material material;
  };

}  // namespace render

#endif  // RENDER_SPHERE_HPP
