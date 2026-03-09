#pragma once

#include "../vm/value.h"
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace lumen {

class ObjFunction;

// Represents the likely type recorded for a specific operand at a specific
// byte-offset. For example, what type was observed for `+` operands.
struct TypeProfile {
  ValueType type;
  int observed_count;

  TypeProfile() : type(ValueType::NIL), observed_count(0) {}
  explicit TypeProfile(ValueType t) : type(t), observed_count(1) {}
};

class Profiler {
public:
  Profiler();
  ~Profiler();

  // To be called from the interpreter loop when executing type-dependent
  // instructions
  void record_type(ObjFunction *function, size_t instruction_offset,
                   Value value);

  // Retrieves profiling data for compiling a function
  std::unordered_map<size_t, TypeProfile> get_profile(ObjFunction *function);

private:
  // Maps function pointer + instruction offset -> Type Profile
  // Using a simplified map for MVP. In a real system, this could be stored
  // directly inline or alongside the Chunk instructions.
  std::unordered_map<ObjFunction *, std::unordered_map<size_t, TypeProfile>>
      data;
};

// Global singleton or instance owned by VM
extern Profiler jit_profiler;

} // namespace lumen
