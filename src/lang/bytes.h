#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace lumen {

class Bytes {
public:
  std::vector<uint8_t> data;

  Bytes() = default;
  explicit Bytes(size_t size) : data(size, 0) {}
  Bytes(const uint8_t *ptr, size_t size) : data(ptr, ptr + size) {}
  explicit Bytes(const std::string &str) : data(str.begin(), str.end()) {}
  explicit Bytes(const std::vector<uint8_t> &vec) : data(vec) {}

  size_t size() const { return data.size(); }
  bool is_empty() const { return data.empty(); }

  uint8_t get(size_t index) const {
    if (index >= data.size())
      throw std::out_of_range("Bytes index out of range");
    return data[index];
  }

  void set(size_t index, uint8_t val) {
    if (index >= data.size())
      throw std::out_of_range("Bytes index out of range");
    data[index] = val;
  }

  void append(uint8_t val) { data.push_back(val); }
  void append(const Bytes &other) {
    data.insert(data.end(), other.data.begin(), other.data.end());
  }

  std::string to_string() const {
    return std::string(data.begin(), data.end());
  }

  std::string to_hex() const;
  static Bytes from_hex(const std::string &hex);
};

} // namespace lumen
