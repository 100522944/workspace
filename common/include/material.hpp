#pragma once
#include "vector.hpp"
#include <random>
#include <string>

namespace render {

  enum class MaterialType { Matte, Metal, Refractive };

  // Struct grouping material properties (to avoid long parameter lists)
  struct MaterialProperties {
    std::string name{"default"};
    MaterialType type{MaterialType::Matte};
    double r{0.0};
    double g{0.0};
    double b{0.0};
    double diffusion{0.0};
    double refraction{1.0};
  };

  class Material {
  private:
    std::string name;
    MaterialType type;
    double r{0.0};
    double g{0.0};
    double b{0.0};
    double diffusion{0.0};
    double refraction{1.0};
    // mutable std::mt19937_64 generator{std::random_device{}()};

  public:
    // Constructors
    Material();                                   // Default
    explicit Material(MaterialProperties props);  // Preferred constructor
    Material(std::string n, MaterialType t, double rr, double gg, double bb, double diff,
             double refr);  // Delegates to the one above

    // Utility method
    [[nodiscard]] std::string to_string() const;

    [[nodiscard]] MaterialType get_type() const noexcept;
    [[nodiscard]] Vector get_reflectance() const noexcept;
    [[nodiscard]] Vector get_diffusion() const noexcept;
    [[nodiscard]] double get_refraction_index() const noexcept;

    [[nodiscard]] std::string const & get_name() const noexcept;
  };

  [[nodiscard]] std::mt19937_64 & rng();

}  // namespace render
