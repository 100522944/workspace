#ifndef RENDER_CYLINDER_HPP
#define RENDER_CYLINDER_HPP

#include "material.hpp"
#include "vector.hpp"
// #include <string>
using namespace std;

namespace render {

  /**
   * @brief Represents a cylinder in 3D space.
   *
   * A cylinder is defined by:
   * - The center position C (midpoint between top and bottom bases)
   * - The radius r
   * - The axis Vector a (direction and height of the cylinder)
   *
   * Height h of the cylinder can be obtained as the magnitude of the axis Vector: h = |a|.
   */
  class Cylinder {
  public:
    // Constructors
    Cylinder();
    Cylinder(Vector const & c, double r, Vector const & axis, Material mat);

    // Accessors
    [[nodiscard]] Vector const & get_center() const noexcept;
    [[nodiscard]] double get_radius() const noexcept;
    [[nodiscard]] Vector const & get_axis() const noexcept;
    [[nodiscard]] Material const & get_material() const noexcept;

    // Mutators
    void set_center(Vector const & c) noexcept;
    void set_radius(double r);
    void set_axis(Vector const & axis);
    void set_material(Material const & mat);

    // Utility
    [[nodiscard]] double height() const noexcept;  ///< Returns the magnitude of the axis Vector

  private:
    Vector center;      // Center of the cylinder
    double radius;      // Radius
    Vector axis;        // Axis Vector
    Material material;  // Material                ///< Name of associated material
  };

}  // namespace render

#endif  // RENDER_CYLINDER_HPP
