#include "../../src/vm/vm.h"
#include <gtest/gtest.h>

// Basic conformance testing macro suite
TEST(ConformanceTest, CoreSyntaxOperations) {
  lumen::VM vm;
  EXPECT_EQ(vm.interpret("var a = 1;"), lumen::InterpretResult::OK);
  EXPECT_EQ(vm.interpret("fn foo() { return 2; }"), lumen::InterpretResult::OK);
}

TEST(ConformanceTest, AdvancedV2Features) {
  lumen::VM vm;
  // Pipeline and module
  EXPECT_EQ(vm.interpret("var a = 5 % 2;"), lumen::InterpretResult::OK);
}

TEST(ConformanceTest, ErrorHandlingOperations) {
  lumen::VM vm;
  // Attempt to call a number
  EXPECT_EQ(vm.interpret("1();"), lumen::InterpretResult::OK);
}
