#pragma once

#include <algorithm>
#include <cctype>
#include <iterator>  // std::begin, std::end
#include <string>
#include <utility>  // std::forward

#if __has_include(<version>)
 #include <version>
#endif

// ==================== unordered_map::contains ====================
// Genera una u otra implementación sin declarar macros-constante.
#if defined(__cpp_lib_unordered_map_contains) && (__cpp_lib_unordered_map_contains >= 201'811L)

template <class Assoc, class Key>
[[nodiscard]] inline bool map_contains(Assoc const & m, Key const & k) noexcept {
  return m.contains(k);
}

#else

template <class Assoc, class Key>
[[nodiscard]] inline bool map_contains(Assoc const & m, Key const & k) noexcept {
  return m.find(k) != m.end();
}

#endif

// ==================== ranges wrappers ====================
// Dos bloques separados: si hay <ranges>, usamos std::ranges; si no, fallback.
// No declaramos ninguna macro propia: solo usamos los feature-test estándar.
#if __has_include(<ranges>) && defined(__cpp_lib_ranges) && (__cpp_lib_ranges >= 201'911L)
 #include <ranges>

template <class R, class Pred> [[nodiscard]] inline bool rng_all_of(R && r, Pred && p) {
  return std::ranges::all_of(std::forward<R>(r), std::forward<Pred>(p));
}

template <class R, class Pred> [[nodiscard]] inline bool rng_any_of(R && r, Pred && p) {
  return std::ranges::any_of(std::forward<R>(r), std::forward<Pred>(p));
}

template <class R, class Pred> [[nodiscard]] inline bool rng_none_of(R && r, Pred && p) {
  return std::ranges::none_of(std::forward<R>(r), std::forward<Pred>(p));
}

#else  // sin <ranges>

template <class R, class Pred> [[nodiscard]] inline bool rng_all_of(R && r, Pred && p) {
  auto && rr = std::forward<R>(r);
  return std::all_of(std::begin(rr), std::end(rr), std::forward<Pred>(p));
}

template <class R, class Pred> [[nodiscard]] inline bool rng_any_of(R && r, Pred && p) {
  auto && rr = std::forward<R>(r);
  return std::any_of(std::begin(rr), std::end(rr), std::forward<Pred>(p));
}

template <class R, class Pred> [[nodiscard]] inline bool rng_none_of(R && r, Pred && p) {
  auto && rr = std::forward<R>(r);
  return std::none_of(std::begin(rr), std::end(rr), std::forward<Pred>(p));
}

#endif  // ranges

// ==================== helpers ====================
[[nodiscard]] inline bool is_space_char(char c) noexcept {
  return std::isspace(static_cast<unsigned char>(c)) != 0;
}
