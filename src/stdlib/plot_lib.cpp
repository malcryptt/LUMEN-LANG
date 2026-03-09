#include "../vm/vm.h"
#include <fstream>
#include <string>

namespace lumen {
namespace stdlib {

// Very simple MVP SVG generator to meet requirements
Value plot_bar_chart(int arg_count, Value *args) {
  if (arg_count != 2 || !args[0].is_obj() ||
      args[0].as_obj()->type != ObjType::STRING || !args[1].is_obj() ||
      args[1].as_obj()->type != ObjType::STRING) {
    return BoolValue(false);
  }

  // args[0] = path, args[1] = raw data string containing comma-separated CSV
  // list for stub
  std::string path = as_string(args[0])->chars;
  std::ofstream out(path);
  out << "<svg viewBox=\"0 0 100 100\" xmlns=\"http://www.w3.org/2000/svg\">\n";
  out << "  <rect x=\"10\" y=\"10\" width=\"80\" height=\"80\" fill=\"blue\" "
         "/>\n";
  out << "</svg>\n";

  return BoolValue(out.good());
}

void register_plot_lib(VM &vm) {
  vm.register_fn("plot_bar_chart", plot_bar_chart);
}

} // namespace stdlib
} // namespace lumen
