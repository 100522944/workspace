#include "../include/sphere.hpp"    // your own header
#include "../include/material.hpp"  // Material
#include <cmath>
#include <stdexcept>  // for std::invalid_argument
#include <utility>    // std::move

namespace render {

  // Default constructor
  Sphere::Sphere() : center(Vector(0.0, 0.0, 0.0)), radius(1.0) { }

  // Parameterized constructor
  Sphere::Sphere(Vector const & c, double r, Material mat)
      : center(c), radius(r), material(std::move(mat)) {
    if (r <= 0.0) {
      throw std::invalid_argument("Sphere radius must be positive");
    }
  }

  // Getters
  Vector const & Sphere::get_center() const noexcept {
    return center;
  }

  double Sphere::get_radius() const noexcept {
    return radius;
  }

  Material const & Sphere::get_material() const noexcept {
    return material;
  }

  // Setters
  void Sphere::set_center(Vector const & c) noexcept {
    center = c;
  }

  void Sphere::set_radius(double r) {
    if (r <= 0.0) {
      throw std::invalid_argument("Sphere radius must be positive");
    }
    radius = r;
  }

  void Sphere::set_material(Material const & mat) {
    material = mat;
  }

}  // namespace render
