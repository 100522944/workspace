#pragma once
#include <cmath>
#include <ostream>

namespace render {

  /// 3D vector used for positions, directions and colors.
  ///
  /// Provides basic arithmetic operations, dot and cross products and normalization helpers.
  class Vector {
  public:
    /// Components of the vector.
    double x, y, z;

    /// Default-constructs the zero vector (0,0,0).
    constexpr Vector() noexcept : x(0.0), y(0.0), z(0.0) { }

    /// Constructs a vector with the given components.
    constexpr Vector(double xx, double yy, double zz) noexcept : x(xx), y(yy), z(zz) { }

    /// Adds two vectors component-wise.
    Vector operator+(Vector const & other) const noexcept {
      return {x + other.x, y + other.y, z + other.z};
    }

    /// Subtracts two vectors component-wise.
    Vector operator-(Vector const & other) const noexcept {
      return {x - other.x, y - other.y, z - other.z};
    }

    /// Multiplies all components by a scalar.
    Vector operator*(double scalar) const noexcept { return {x * scalar, y * scalar, z * scalar}; }

    /// Divides all components by a scalar.
    Vector operator/(double scalar) const noexcept {
      double const inv = 1.0 / scalar;
      return {x * inv, y * inv, z * inv};
    }

    // Compound assignment operators
    /// Adds another vector to this vector component-wise.
    Vector & operator+=(Vector const & other) noexcept {
      x += other.x;
      y += other.y;
      z += other.z;
      return *this;
    }

    /// Subtracts another vector from this vector component-wise.
    Vector & operator-=(Vector const & other) noexcept {
      x -= other.x;
      y -= other.y;
      z -= other.z;
      return *this;
    }

    /// Multiplies all components of this vector by a scalar.
    Vector & operator*=(double scalar) noexcept {
      x *= scalar;
      y *= scalar;
      z *= scalar;
      return *this;
    }

    /// Divides all components of this vector by a scalar.
    Vector & operator/=(double scalar) noexcept {
      double const inv = 1.0 / scalar;
      x *= inv;
      y *= inv;
      z *= inv;
      return *this;
    }

    /// Returns the dot product between this vector and another one.
    [[nodiscard]] double dot(Vector const & other) const noexcept {
      return x * other.x + y * other.y + z * other.z;
    }

    /// Returns the cross product between this vector and another one.
    [[nodiscard]] Vector cross(Vector const & other) const noexcept {
      return {y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x};
    }

    /// Returns the component-wise multiplication with another vector.
    [[nodiscard]] Vector componentwise_mult(Vector const & other) const noexcept {
      return {x * other.x, y * other.y, z * other.z};
    }

    /// Returns the Euclidean norm (length) of the vector.
    [[nodiscard]] double magnitude() const noexcept { return std::sqrt(x * x + y * y + z * z); }

    /// Returns a normalized (unit-length) version of this vector.
    [[nodiscard]] Vector normalize() const noexcept {
      double const mag2 = x * x + y * y + z * z;
      if (mag2 == 0.0) {
        return *this;
      }
      double const inv_mag = 1.0 / std::sqrt(mag2);
      return {x * inv_mag, y * inv_mag, z * inv_mag};
    }

    /// Returns a vector perpendicular to this vector along the given axis.
    [[nodiscard]] Vector perpendicular_to(Vector const & axis) const noexcept {
      Vector const unit_axis = axis.normalize();
      return *this - unit_axis * (this->dot(unit_axis));
    }

    /// Returns the x component.
    [[nodiscard]] constexpr double get_x() const noexcept { return x; }

    /// Returns the y component.
    [[nodiscard]] constexpr double get_y() const noexcept { return y; }

    /// Returns the z component.
    [[nodiscard]] constexpr double get_z() const noexcept { return z; }

    /// Sets the x component.
    void set_x(double xx) noexcept { x = xx; }

    /// Sets the y component.
    void set_y(double yy) noexcept { y = yy; }

    /// Sets the z component.
    void set_z(double zz) noexcept { z = zz; }
  };

  /// Multiplies a vector by a scalar, allowing scalar * vector syntax.
  [[nodiscard]] inline Vector operator*(double scalar, Vector const & v) noexcept {
    return v * scalar;
  }

  /// Streams a vector as (x, y, z) to an output stream.
  inline std::ostream & operator<<(std::ostream & os, Vector const & v) {
    os << '(' << v.x << ", " << v.y << ", " << v.z << ')';
    return os;
  }

}  // namespace render
