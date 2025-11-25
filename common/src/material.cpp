#include "../include/material.hpp"
#include "../include/vector.hpp"
#include <random>  // std::mt19937_64
#include <sstream>
#include <stdexcept>
#include <string>   // std::string
#include <utility>  // std::move

namespace render {

  std::mt19937_64 & rng() {
    // VARIABLE ESTÁTICA LOCAL
    // Se inicializa UNA sola vez con la semilla 13 (requisito PDF [cite: 176])
    // Todos los materiales que llamen a esta función recibirán ESTA misma instancia.
    static std::mt19937_64 shared_generator(13);

    return shared_generator;
  }

  namespace {

    // Helper: Convert MaterialType to string
    std::string material_type_to_string(MaterialType type) {
      switch (type) {
        case MaterialType::Matte:      return "Matte";
        case MaterialType::Metal:      return "Metal";
        case MaterialType::Refractive: return "Refractive";
        default:                       return "Unknown";
      }
    }

    // Helper: Validate RGB values
    void validate_rgb(double r, double g, double b, std::string const & name) {
      if (r < 0.0 or r > 1.0 or g < 0.0 or g > 1.0 or b < 0.0 or b > 1.0) {
        std::ostringstream oss;
        oss << "Error: Invalid RGB values for material [" << name << "]";
        throw std::invalid_argument(oss.str());
      }
    }

  }  // anonymous namespace

  // ---------------------------------------------------------------------------
  // Constructors
  // ---------------------------------------------------------------------------
  Material::Material() : name("default"), type(MaterialType::Matte) { }

  Material::Material(MaterialProperties props)
      : name(std::move(props.name)), type(props.type), r(props.r), g(props.g), b(props.b),
        diffusion(props.diffusion), refraction(props.refraction) {
    if (type == MaterialType::Matte or type == MaterialType::Metal) {
      validate_rgb(r, g, b, name);
    }
    if (type == MaterialType::Metal and diffusion < 0.0) {
      throw std::invalid_argument("Error: Metal diffusion must be non-negative");
    }
    if (type == MaterialType::Refractive and refraction <= 0.0) {
      throw std::invalid_argument("Error: Refraction index must be positive");
    }
  }

  // Delegating constructor for backward compatibility
  Material::Material(std::string n, MaterialType t, double rr, double gg, double bb, double diff,
                     double refr)
      : Material(MaterialProperties{std::move(n), t, rr, gg, bb, diff, refr}) { }

  // ---------------------------------------------------------------------------
  // Utility method
  // ---------------------------------------------------------------------------
  std::string Material::to_string() const {
    std::ostringstream oss;
    oss << "Material[" << name << "] Type=" << material_type_to_string(type);
    if (type == MaterialType::Matte) {
      oss << " RGB=(" << r << ", " << g << ", " << b << ")";
    } else if (type == MaterialType::Metal) {
      oss << " RGB=(" << r << ", " << g << ", " << b << ") Diff=" << diffusion;
    } else {
      oss << " Refraction=" << refraction;
    }
    return oss.str();
  }

  MaterialType Material::get_type() const noexcept {
    return type;
  }

  Vector Material::get_reflectance() const noexcept {
    return {r, g, b};
  }

  Vector Material::get_diffusion() const noexcept {
    return {diffusion, diffusion, diffusion};
  }

  double Material::get_refraction_index() const noexcept {
    return refraction;
  }

  // material.cpp
  std::string const & Material::get_name() const noexcept {
    return name;
  }

}  // namespace render
