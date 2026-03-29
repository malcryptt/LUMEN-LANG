#include "../vm/vm.h"
#include <dlfcn.h>
#include <iostream>

namespace lumen {
namespace stdlib {

Value ffi_load(int arg_count, Value *args) {
  if (arg_count < 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING) {
    return NilValue();
  }
  const char *path = as_string(args[0])->chars.c_str();
  void *handle = dlopen(path, RTLD_LAZY);
  if (!handle)
    return NilValue();
  return ObjValue(new ObjPointer(handle));
}

Value ffi_get(int arg_count, Value *args) {
  if (arg_count < 2 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::POINTER || !args[1].is_obj() ||
      args[1].as_obj()->type != ObjType::STRING) {
    return NilValue();
  }
  void *handle = as_ptr(args[0]);
  const char *sym = as_string(args[1])->chars.c_str();
  void *fn = dlsym(handle, sym);
  if (!fn)
    return NilValue();
  return ObjValue(new ObjPointer(fn));
}

Value ffi_call(int arg_count, Value *args) {
  if (arg_count < 1 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::POINTER) {
    return NilValue();
  }

  void *fn_ptr = as_ptr(args[0]);
  long rargs[8] = {0};

  for (int i = 1; i < arg_count && i <= 8; ++i) {
    if (args[i].is_number()) {
      rargs[i - 1] = (long)args[i].as_number();
    } else if (args[i].is_obj() && args[i].as_obj()->type == ObjType::STRING) {
      rargs[i - 1] = (long)as_string(args[i])->chars.c_str();
    } else if (args[i].is_obj() && args[i].as_obj()->type == ObjType::POINTER) {
      rargs[i - 1] = (long)as_ptr(args[i]);
    }
  }

  typedef long (*ffi_fn_t)(long, long, long, long, long, long, long, long);
  long result = ((ffi_fn_t)fn_ptr)(rargs[0], rargs[1], rargs[2], rargs[3],
                                   rargs[4], rargs[5], rargs[6], rargs[7]);

  return NumberValue((double)result);
}

void register_ffi(VM &vm) {
  vm.register_fn("ffi_load", ffi_load);
  vm.register_fn("ffi_get", ffi_get);
  vm.register_fn("ffi_call", ffi_call);
}

} // namespace stdlib
} // namespace lumen
