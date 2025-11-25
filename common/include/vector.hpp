#pragma once
#include <cmath>
#include <ostream>

namespace render {

  class Vector {
  public:
    // --- Atributos ---
    double x, y, z;

    // --- Constructores ---
    constexpr Vector() noexcept : x(0.0), y(0.0), z(0.0) { }

    constexpr Vector(double xx, double yy, double zz) noexcept : x(xx), y(yy), z(zz) { }

    // --- Operadores básicos ---
    Vector operator+(Vector const & other) const noexcept {
      return {x + other.x, y + other.y, z + other.z};
    }

    Vector operator-(Vector const & other) const noexcept {
      return {x - other.x, y - other.y, z - other.z};
    }

    Vector operator*(double scalar) const noexcept { return {x * scalar, y * scalar, z * scalar}; }

    Vector operator/(double scalar) const noexcept {
      double const inv = 1.0 / scalar;
      return {x * inv, y * inv, z * inv};
    }

    Vector & operator+=(Vector const & other) noexcept {
      x += other.x;
      y += other.y;
      z += other.z;
      return *this;
    }

    Vector & operator-=(Vector const & other) noexcept {
      x -= other.x;
      y -= other.y;
      z -= other.z;
      return *this;
    }

    Vector & operator*=(double scalar) noexcept {
      x *= scalar;
      y *= scalar;
      z *= scalar;
      return *this;
    }

    Vector & operator/=(double scalar) noexcept {
      double const inv = 1.0 / scalar;
      x *= inv;
      y *= inv;
      z *= inv;
      return *this;
    }

    // --- Operaciones matemáticas ---
    [[nodiscard]] double dot(Vector const & other) const noexcept {
      return x * other.x + y * other.y + z * other.z;
    }

    [[nodiscard]] Vector cross(Vector const & other) const noexcept {
      return {y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x};
    }

    [[nodiscard]] Vector componentwise_mult(Vector const & other) const noexcept {
      return {x * other.x, y * other.y, z * other.z};
    }

    [[nodiscard]] double magnitude() const noexcept { return std::sqrt(x * x + y * y + z * z); }

    [[nodiscard]] Vector normalize() const noexcept {
      double const mag2 = x * x + y * y + z * z;
      if (mag2 == 0.0) {
        return *this;
      }
      double const inv_mag = 1.0 / std::sqrt(mag2);
      return {x * inv_mag, y * inv_mag, z * inv_mag};
    }

    [[nodiscard]] Vector perpendicular_to(Vector const & axis) const noexcept {
      Vector const unit_axis = axis.normalize();
      return *this - unit_axis * (this->dot(unit_axis));
    }

    // --- Getters / setters ---
    [[nodiscard]] constexpr double get_x() const noexcept { return x; }

    [[nodiscard]] constexpr double get_y() const noexcept { return y; }

    [[nodiscard]] constexpr double get_z() const noexcept { return z; }

    void set_x(double xx) noexcept { x = xx; }

    void set_y(double yy) noexcept { y = yy; }

    void set_z(double zz) noexcept { z = zz; }
  };

  // --- Operadores externos ---
  [[nodiscard]] inline Vector operator*(double scalar, Vector const & v) noexcept {
    return v * scalar;
  }

  inline std::ostream & operator<<(std::ostream & os, Vector const & v) {
    os << '(' << v.x << ", " << v.y << ", " << v.z << ')';
    return os;
  }

}  // namespace render
