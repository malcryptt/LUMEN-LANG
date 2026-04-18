#pragma once

#include "value.h"
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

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
  NATIVE_FN,
  BYTES,
  REGEX,
  POINTER,
  TENSOR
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

class ObjPointer : public Obj {
public:
  void *ptr;
  explicit ObjPointer(void *ptr) : Obj(ObjType::POINTER), ptr(ptr) {}
  [[nodiscard]] std::string to_string() const override { return "<ptr>"; }
};

static inline void *as_ptr(Value val) {
  return static_cast<ObjPointer *>(val.as_obj())->ptr;
}

class ObjString : public Obj {
public:
  std::string chars;

  explicit ObjString(std::string chars)
      : Obj(ObjType::STRING), chars(std::move(chars)) {}

  [[nodiscard]] std::string to_string() const override { return chars; }
};

class ObjList : public Obj {
public:
  std::vector<Value> elements;

  ObjList() : Obj(ObjType::LIST) {}

  [[nodiscard]] std::string to_string() const override {
    std::string result = "[";
    for (size_t i = 0; i < elements.size(); ++i) {
      result += elements[i].to_string();
      if (i < elements.size() - 1)
        result += ", ";
    }
    result += "]";
    return result;
  }
};

static inline ObjList *as_list(Value value) {
  return static_cast<ObjList *>(value.as_obj());
}

class ObjMap : public Obj {
public:
  std::map<Value, Value> table;

  ObjMap() : Obj(ObjType::MAP) {}

  [[nodiscard]] std::string to_string() const override { return "{...}"; }
};

static inline ObjMap *as_map(Value value) {
  return static_cast<ObjMap *>(value.as_obj());
}

static inline ObjString *as_string(Value value) {
  return static_cast<ObjString *>(value.as_obj());
}

class ObjBytes : public Obj {
public:
  std::vector<uint8_t> data;

  ObjBytes() : Obj(ObjType::BYTES) {}

  [[nodiscard]] std::string to_string() const override { return "<bytes>"; }
};

static inline ObjBytes *as_bytes(Value value) {
  return static_cast<ObjBytes *>(value.as_obj());
}

class ObjRegex : public Obj {
public:
  std::string pattern;
  std::string flags;

  ObjRegex(std::string pattern, std::string flags)
      : Obj(ObjType::REGEX), pattern(std::move(pattern)),
        flags(std::move(flags)) {}

  [[nodiscard]] std::string to_string() const override {
    return "/" + pattern + "/" + flags;
  }
};

static inline ObjRegex *as_regex(Value value) {
  return static_cast<ObjRegex *>(value.as_obj());
}

typedef Value (*NativeFnPtr)(int arg_count, Value *args);
using NativeFnObj = std::function<Value(int, Value *)>;

class ObjNative : public Obj {
public:
  NativeFnPtr function;
  NativeFnObj fn_object; // Used for capturing lambdas
  int arity;

  ObjNative(NativeFnPtr function, int arity)
      : Obj(ObjType::NATIVE_FN), function(function), arity(arity) {}

  // Constructor for capturing lambdas / std::function
  ObjNative(NativeFnObj fn, int arity)
      : Obj(ObjType::NATIVE_FN), function(nullptr), fn_object(std::move(fn)),
        arity(arity) {}

  [[nodiscard]] std::string to_string() const override { return "<native fn>"; }
};

static inline ObjNative *as_native(Value value) {
  return static_cast<ObjNative *>(value.as_obj());
}

} // namespace lumen
