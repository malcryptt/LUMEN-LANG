#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_s3_upload(int arg_count, Value *args) { return BoolValue(true); }

Value pixel_s3_download(int arg_count, Value *args) {
  return ObjValue(new ObjString("<binary blob>"));
}

void register_pixel_s3(VM &vm) {
  vm.register_fn("s3_upload", pixel_s3_upload);
  vm.register_fn("s3_download", pixel_s3_download);
}

} // namespace stdlib
} // namespace lumen
