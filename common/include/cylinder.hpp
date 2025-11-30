#ifndef RENDER_CYLINDER_HPP
#define RENDER_CYLINDER_HPP

#include "material.hpp"
#include "vector.hpp"

using namespace std;

namespace render {

  /// Represents a 3D cylinder object in the scene.
  ///
  /// The cylinder is defined by a center point, a radius, an axis vector and a material.
  class Cylinder {
  public:
    /// Constructs a degenerate cylinder with default parameters.
    Cylinder();

    /// Constructs a cylinder from its center, radius, axis direction and material.
    ///
    /// \param c     Center of the cylinder.
    /// \param r     Radius of the cylinder (must be positive).
    /// \param axis  Axis vector pointing from the bottom base to the top base.
    /// \param mat   Material assigned to the cylinder.
    Cylinder(Vector const & c, double r, Vector const & axis, Material mat);

    /// Returns the center of the cylinder.
    [[nodiscard]] Vector const & get_center() const noexcept;

    /// Returns the radius of the cylinder.
    [[nodiscard]] double get_radius() const noexcept;

    /// Returns the axis vector of the cylinder.
    [[nodiscard]] Vector const & get_axis() const noexcept;

    /// Returns the material assigned to the cylinder.
    [[nodiscard]] Material const & get_material() const noexcept;

    /// Sets the center of the cylinder.
    void set_center(Vector const & c) noexcept;

    /// Sets the radius of the cylinder (but it must be positive).
    void set_radius(double r);

    /// Sets the axis vector of the cylinder.
    void set_axis(Vector const & axis);

    /// Sets the material assigned to the cylinder.
    void set_material(Material const & mat);

    /// Returns the height of the cylinder, which is the magnitude of the axis vector.
    [[nodiscard]] double height() const noexcept;

  private:
    /// Center point of the cylinder.
    Vector center;

    /// Radius of the cylinder.
    double radius;

    /// Axis vector of the cylinder.
    Vector axis;

    /// Material assigned to the cylinder.
    Material material;
  };

}  // namespace render

#endif  // RENDER_CYLINDER_HPP
