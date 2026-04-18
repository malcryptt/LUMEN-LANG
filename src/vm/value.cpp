#include "value.h"
#include "object.h"
#include <sstream>

namespace lumen {

std::string Value::to_string() const {
  switch (type) {
  case ValueType::NIL:
    return "nil";
  case ValueType::BOOL:
    return as.boolean ? "true" : "false";
  case ValueType::NUMBER: {
    std::ostringstream ss;
    ss << as.number;
    return ss.str();
  }
  case ValueType::OBJ:
    return as.obj->to_string();
  default:
    return "unknown";
  }
}

bool Value::operator==(const Value &other) const {
  if (type != other.type)
    return false;
  switch (type) {
  case ValueType::NIL:
    return true;
  case ValueType::BOOL:
    return as.boolean == other.as.boolean;
  case ValueType::NUMBER:
    return as.number == other.as.number;
  case ValueType::OBJ: {
    if (as.obj->type == ObjType::STRING &&
        other.as.obj->type == ObjType::STRING) {
      return as_string(*this)->chars == as_string(other)->chars;
    }
    return as.obj == other.as.obj; // Reference equality for others.
  }
  default:
    return false;
  }
}

bool Value::operator<(const Value &other) const {
  if (type != other.type)
    return type < other.type;
  switch (type) {
  case ValueType::NIL:
    return false;
  case ValueType::BOOL:
    return as.boolean < other.as.boolean;
  case ValueType::NUMBER:
    return as.number < other.as.number;
  case ValueType::OBJ: {
    if (as.obj->type != other.as.obj->type)
      return as.obj->type < other.as.obj->type;
    if (as.obj->type == ObjType::STRING) {
      return as_string(*this)->chars < as_string(other)->chars;
    }
    return as.obj < other.as.obj;
  }
  default:
    return false;
  }
}

} // namespace lumen
