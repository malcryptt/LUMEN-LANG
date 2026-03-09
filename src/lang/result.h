#pragma once

#include <functional>
#include <stdexcept>
#include <string>
#include <variant>

namespace lumen {

// Error type for Result
struct Error {
  std::string message;
  Error(std::string msg) : message(std::move(msg)) {}
};

template <typename T, typename E = Error> class Result {
private:
  std::variant<T, E> data;
  bool holds_ok; // Faster check than std::holds_alternative

public:
  static Result Ok(T value) {
    return Result(std::in_place_type<T>, std::move(value));
  }
  static Result Err(E error) {
    return Result(std::in_place_type<E>, std::move(error));
  }

  template <typename U>
  Result(std::in_place_type_t<T>, U &&value)
      : data(std::in_place_type<T>, std::forward<U>(value)), holds_ok(true) {}

  template <typename U>
  Result(std::in_place_type_t<E>, U &&error)
      : data(std::in_place_type<E>, std::forward<U>(error)), holds_ok(false) {}

  bool is_ok() const { return holds_ok; }
  bool is_err() const { return !holds_ok; }

  const T &unwrap() const {
    if (!is_ok())
      throw std::runtime_error("Called unwrap on an Err value");
    return std::get<T>(data);
  }

  T &unwrap() {
    if (!is_ok())
      throw std::runtime_error("Called unwrap on an Err value");
    return std::get<T>(data);
  }

  const E &unwrap_err() const {
    if (is_ok())
      throw std::runtime_error("Called unwrap_err on an Ok value");
    return std::get<E>(data);
  }

  const T &unwrap_or(const T &default_value) const {
    return is_ok() ? std::get<T>(data) : default_value;
  }

  template <typename F>
  auto map(F &&f) const -> Result<decltype(f(std::declval<T>())), E> {
    using U = decltype(f(std::declval<T>()));
    if (is_ok())
      return Result<U, E>::Ok(f(std::get<T>(data)));
    return Result<U, E>::Err(std::get<E>(data));
  }
};

} // namespace lumen
