#include "profiler.h"
#include "../vm/call_frame.h"

namespace lumen {

Profiler jit_profiler;

Profiler::Profiler() = default;
Profiler::~Profiler() = default;

void Profiler::record_type(ObjFunction *function, size_t instruction_offset,
                           Value value) {
  auto &function_profile = data[function];
  auto &profile = function_profile[instruction_offset];

  if (profile.observed_count == 0) {
    profile.type = value.type;
    profile.observed_count = 1;
  } else {
    // Simple megamorphic fallback logic for the MVP
    if (profile.type != value.type) {
      // Polymorphic types encountered
      // For MVP purposes, we'll just track the latest or keep a simplistic
      // union logic. Let's just track the first one seen as primary for now. A
      // more advanced engine would track an array of types or widen to "ANY".
    }
    profile.observed_count++;
  }
}

std::unordered_map<size_t, TypeProfile>
Profiler::get_profile(ObjFunction *function) {
  if (data.find(function) != data.end()) {
    return data[function];
  }
  return {};
}

} // namespace lumen
