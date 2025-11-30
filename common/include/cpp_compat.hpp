#pragma once

#include <algorithm>
#include <cctype>
#include <iterator>  // std::begin, std::end
#include <string>
#include <utility>  // std::forward

#if __has_include(<version>)
 #include <version>
#endif

#if defined(__cpp_lib_unordered_map_contains) && (__cpp_lib_unordered_map_contains >= 201'811L)

/// Checks whether an associative container contains a given key.
///
/// This wraps either Assoc::contains, when it is available, or falls back
/// to a find-based implementation for older standard libraries.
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

// Two separate blocks: if <ranges> is available, we use std::ranges; if not, we fallback.
// We do not declare any custom macros: we only use standard feature-test macros.

#if __has_include(<ranges>) && defined(__cpp_lib_ranges) && (__cpp_lib_ranges >= 201'911L)
 #include <ranges>

/// Returns true if the predicate holds for all elements in the range.
///
/// This is a small helper that mimics std::ranges::all_of for pre-C++20 code.
template <class R, class Pred> [[nodiscard]] inline bool rng_all_of(R && r, Pred && p) {
  return std::ranges::all_of(std::forward<R>(r), std::forward<Pred>(p));
}

/// Returns true if the predicate holds for at least one element in the range.
///
/// This is a small helper that mimics std::ranges::any_of for pre-C++20 code.
template <class R, class Pred> [[nodiscard]] inline bool rng_any_of(R && r, Pred && p) {
  return std::ranges::any_of(std::forward<R>(r), std::forward<Pred>(p));
}

/// Returns true if the predicate does not hold for any element in the range.
///
/// This is a small helper that mimics std::ranges::none_of for pre-C++20 code.
template <class R, class Pred> [[nodiscard]] inline bool rng_none_of(R && r, Pred && p) {
  return std::ranges::none_of(std::forward<R>(r), std::forward<Pred>(p));
}

#else  // without <ranges>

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

/// Returns true if the given character is a whitespace character according to std::isspace.
///
/// This function is locale-independent and safe to use with char types.
[[nodiscard]] inline bool is_space_char(char c) noexcept {
  return std::isspace(static_cast<unsigned char>(c)) != 0;
}
