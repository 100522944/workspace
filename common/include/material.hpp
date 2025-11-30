#pragma once
#include "vector.hpp"
#include <random>
#include <string>

namespace render {

  /// Enumeration of the supported material models used by the renderer.
  enum class MaterialType { Matte, Metal, Refractive };

  /// Plain-data container grouping material properties.
  ///
  /// This is used to avoid long parameter lists when constructing a Material and to keep
  /// material-related values together.
  struct MaterialProperties {
    std::string name{"default"};
    MaterialType type{MaterialType::Matte};
    double r{0.0};
    double g{0.0};
    double b{0.0};
    double diffusion{0.0};
    double refraction{1.0};
  };

  /// Material model used during shading.
  ///
  /// Encapsulates reflectance color, diffusion factor and index of refraction
  /// together with a user-visible name and a material type.
  class Material {
  private:
    std::string name;
    MaterialType type;
    double r{0.0};
    double g{0.0};
    double b{0.0};
    double diffusion{0.0};
    double refraction{1.0};

  public:
    /// Constructs a default material with neutral properties.
    Material();  // Default

    /// Constructs a material from an aggregate of material properties.
    explicit Material(MaterialProperties props);  // Preferred constructor

    /// Convenience constructor that forwards individual fields into MaterialProperties.
    ///
    /// This overload avoids having to create a MaterialProperties instance explicitly.
    Material(std::string n, MaterialType t, double rr, double gg, double bb, double diff,
             double refr);  // Delegates to the one above

    /// Returns a string representation of the material.
    [[nodiscard]] std::string to_string() const;

    /// Returns the material type (matte, metal, refractive).
    [[nodiscard]] MaterialType get_type() const noexcept;

    /// Returns the RGB reflectance color as a Vector in [0,1].
    [[nodiscard]] Vector get_reflectance() const noexcept;

    /// Returns the diffusion factor used for matte materials.
    [[nodiscard]] Vector get_diffusion() const noexcept;

    /// Returns the index of refraction used for refractive materials.
    [[nodiscard]] double get_refraction_index() const noexcept;

    /// Returns the user-visible name of the material.
    [[nodiscard]] std::string const & get_name() const noexcept;
  };

  /// Returns a reference to the global pseudo-random number generator.
  ///
  /// This RNG is shared by the rendering code that needs reproducible randomness.
  [[nodiscard]] std::mt19937_64 & rng();

}  // namespace render
