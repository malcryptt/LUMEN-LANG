#pragma once

#include "value.h"
#include <string>

namespace lumen {

enum class ObjType {
  STRING,
  FUNCTION,
  CLOSURE,
  UPVALUE,
  LIST,
  MAP,
  CLASS,
  INSTANCE,
  BOUND_METHOD,
  NATIVE_FN
};

class Obj {
public:
  ObjType type;
  bool is_marked;
  Obj *next;

  explicit Obj(ObjType type) : type(type), is_marked(false), next(nullptr) {}
  virtual ~Obj() = default;

  [[nodiscard]] virtual std::string to_string() const = 0;
};

class ObjString : public Obj {
public:
  std::string chars;

  explicit ObjString(std::string chars)
      : Obj(ObjType::STRING), chars(std::move(chars)) {}

  [[nodiscard]] std::string to_string() const override { return chars; }
};

static inline ObjString *as_string(Value value) {
  return static_cast<ObjString *>(value.as_obj());
}

typedef Value (*NativeFnPtr)(int arg_count, Value *args);

class ObjNative : public Obj {
public:
  NativeFnPtr function;
  int arity;

  ObjNative(NativeFnPtr function, int arity)
      : Obj(ObjType::NATIVE_FN), function(function), arity(arity) {}

  [[nodiscard]] std::string to_string() const override { return "<native fn>"; }
};

static inline ObjNative *as_native(Value value) {
  return static_cast<ObjNative *>(value.as_obj());
}

} // namespace lumen
