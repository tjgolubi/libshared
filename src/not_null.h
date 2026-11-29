#pragma once

#include <cstddef>
#include <stdexcept>
#include <type_traits>

template<typename Pointer> requires std::is_pointer_v<Pointer>
class not_null {
 private:
  Pointer _pointer;

 public:
  explicit constexpr not_null(Pointer pointer) : _pointer{pointer} {
    if (_pointer == nullptr)
      throw std::invalid_argument{"not_null requires a non-null pointer"};
  }

  not_null(std::nullptr_t) = delete;

  [[nodiscard]]
  constexpr Pointer get() const noexcept { return _pointer; }

  [[nodiscard]]
  constexpr Pointer operator->() const noexcept { return get(); }

  [[nodiscard]]
  constexpr decltype(auto) operator*() const noexcept { return *get(); }
}; // not_null
