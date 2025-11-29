#include "../include/cylinder.hpp"
#include "../include/material.hpp"
#include <cmath>
#include <stdexcept>
#include <utility>

namespace render {

  // Default constructor
  Cylinder::Cylinder()
      : center(Vector(0.0, 0.0, 0.0)), radius(1.0),
        axis(Vector(0.0, 1.0, 0.0))  // Default axis along Y
  { }

  // Parameterized constructor
  Cylinder::Cylinder(Vector const & c, double r, Vector const & ax, Material mat)
      : center(c), radius(r), axis(ax), material(std::move(mat)) {
    if (r <= 0.0) {
      throw std::invalid_argument("Cylinder radius must be positive");
    }
  }

  // Getters
  Vector const & Cylinder::get_center() const noexcept {
    return center;
  }

  double Cylinder::get_radius() const noexcept {
    return radius;
  }

  Vector const & Cylinder::get_axis() const noexcept {
    return axis;
  }

  Material const & Cylinder::get_material() const noexcept {
    return material;
  }

  // Setters
  void Cylinder::set_center(Vector const & c) noexcept {
    center = c;
  }

  void Cylinder::set_radius(double r) {
    if (r <= 0.0) {
      throw std::invalid_argument("Cylinder radius must be positive");
    }
    radius = r;
  }

  void Cylinder::set_axis(Vector const & ax) {
    axis = ax;
  }

  void Cylinder::set_material(Material const & mat) {
    material = mat;
  }

  double Cylinder::height() const noexcept {
    return axis.magnitude();
  }

}  // namespace render
