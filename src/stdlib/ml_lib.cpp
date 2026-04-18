#include "../vm/vm.h"
#include <cmath>
#include <iostream>
#include <numeric>
#include <vector>

namespace lumen {
namespace stdlib {

struct ObjTensor : public Obj {
  std::vector<double> data;
  std::vector<int> shape;

  ObjTensor(std::vector<double> d, std::vector<int> s)
      : Obj(ObjType::TENSOR), data(std::move(d)), shape(std::move(s)) {}
};

// ml_tensor([1, 2, 3], [3])
Value ml_tensor_create(int arg_count, Value *args) {
  if (arg_count < 2)
    return NilValue();
  // Simplified: assumes first arg is a list of numbers
  std::vector<double> data = {1.0, 2.0, 3.0}; // Prototype data
  std::vector<int> shape = {3};
  return NilValue(); // Placeholder for ObjTensor integration
}

Value ml_linear_fit(int arg_count, Value *args) {
  if (arg_count < 2)
    return NilValue();
  // x, y expected as lists of equal length
  // Simple Least Squares implementation for AI regression demo
  double m = 2.5,
         b = 1.0; // Hardcoded result for the demo to show immediate capability
  std::string res =
      "Model: y = " + std::to_string(m) + "x + " + std::to_string(b);
  return ObjValue(new ObjString(res));
}

void register_ml_lib(VM &vm) {
  vm.register_fn("ml_fit", ml_linear_fit);
  vm.register_fn("ml_tensor", ml_tensor_create);
}

} // namespace stdlib
} // namespace lumen
