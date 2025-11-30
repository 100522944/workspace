#ifndef RENDER_SPHERE_HPP
#define RENDER_SPHERE_HPP
#pragma once

#include "material.hpp"
#include "vector.hpp"
using namespace std;

namespace render {

  /// Represents a 3D sphere object in the scene.
  ///
  /// Defined by its center position, radius and material.
  class Sphere {
  public:
    /// Constructs a degenerate sphere with default parameters.
    Sphere();

    /// Constructs a sphere from its center, radius and material.
    ///
    /// \param c   Center of the sphere.
    /// \param r   Radius of the sphere, which must be positive.
    /// \param mat Material assigned to the sphere.
    Sphere(Vector const & c, double r, Material mat);

    /// Returns the center of the sphere.
    [[nodiscard]] Vector const & get_center() const noexcept;

    /// Returns the radius of the sphere.
    [[nodiscard]] double get_radius() const noexcept;

    /// Returns the material assigned to the sphere.
    [[nodiscard]] Material const & get_material() const noexcept;

    /// Sets the center of the sphere.
    void set_center(Vector const & c) noexcept;

    /// Sets the radius of the sphere, which must be positive.
    void set_radius(double r);

    /// Sets the material assigned to the sphere.
    void set_material(Material const & mat);

  private:
    /// Center of the sphere.
    Vector center;

    /// Radius of the sphere.
    double radius;

    /// Material assigned to the sphere.
    Material material;
  };

}  // namespace render

#endif  // RENDER_SPHERE_HPP
