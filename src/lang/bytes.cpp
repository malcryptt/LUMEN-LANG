#include "bytes.h"
#include <iomanip>
#include <sstream>

namespace lumen {

std::string Bytes::to_hex() const {
  std::stringstream ss;
  ss << std::hex << std::setfill('0');
  for (uint8_t byte : data) {
    ss << std::setw(2) << static_cast<int>(byte);
  }
  return ss.str();
}

Bytes Bytes::from_hex(const std::string &hex) {
  if (hex.length() % 2 != 0) {
    throw std::invalid_argument("Hex string must have an even length");
  }
  Bytes result;
  result.data.reserve(hex.length() / 2);
  for (size_t i = 0; i < hex.length(); i += 2) {
    std::string byteString = hex.substr(i, 2);
    uint8_t byte =
        static_cast<uint8_t>(strtol(byteString.c_str(), nullptr, 16));
    result.data.push_back(byte);
  }
  return result;
}

} // namespace lumen
