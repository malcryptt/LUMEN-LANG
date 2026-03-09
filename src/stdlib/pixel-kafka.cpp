#include "../vm/vm.h"
#include <iostream>

namespace lumen {
namespace stdlib {

Value pixel_kafka_produce(int arg_count, Value *args) {
  return BoolValue(true);
}

Value pixel_kafka_consume(int arg_count, Value *args) {
  return ObjValue(new ObjString("<kafka message>"));
}

void register_pixel_kafka(VM &vm) {
  vm.register_fn("kafka_produce", pixel_kafka_produce);
  vm.register_fn("kafka_consume", pixel_kafka_consume);
}

} // namespace stdlib
} // namespace lumen
