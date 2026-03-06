#pragma once

#include <string>
#include <variant>

namespace lumen {

class Obj; // Forward declaration for heap objects

enum class ValueType {
    NIL,
    BOOL,
    NUMBER,
    OBJ
};

class Value {
public:
    ValueType type;
    union {
        bool boolean;
        double number;
        Obj* obj;
    } as;

    Value() : type(ValueType::NIL) { as.number = 0; }
    explicit Value(bool b) : type(ValueType::BOOL) { as.boolean = b; }
    explicit Value(double n) : type(ValueType::NUMBER) { as.number = n; }
    explicit Value(Obj* o) : type(ValueType::OBJ) { as.obj = o; }

    [[nodiscard]] bool is_nil() const { return type == ValueType::NIL; }
    [[nodiscard]] bool is_bool() const { return type == ValueType::BOOL; }
    [[nodiscard]] bool is_number() const { return type == ValueType::NUMBER; }
    [[nodiscard]] bool is_obj() const { return type == ValueType::OBJ; }

    [[nodiscard]] bool as_bool() const { return as.boolean; }
    [[nodiscard]] double as_number() const { return as.number; }
    [[nodiscard]] Obj* as_obj() const { return as.obj; }

    [[nodiscard]] std::string to_string() const;
    bool operator==(const Value& other) const;
};

// Inline helper functions
inline Value NilValue() { return Value(); }
inline Value BoolValue(bool b) { return Value(b); }
inline Value NumberValue(double n) { return Value(n); }
inline Value ObjValue(Obj* o) { return Value(o); }

} // namespace lumen
